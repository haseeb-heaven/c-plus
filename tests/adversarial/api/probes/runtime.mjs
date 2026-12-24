import net from "node:net";
import { existsSync } from "node:fs";
import path from "node:path";
import os from "node:os";
import { nextIp, httpProbe, getRequest } from "./common.mjs";

function runProbe(id, description, source, expectationCheck, assertion, timeoutMs = 30000) {
  return httpProbe({
    id,
    category: id.startsWith("wasi-") ? "wasi-timeout" : id.startsWith("memory-") ? "memory-exhaustion" : id.startsWith("fs-") ? "filesystem-isolation" : "network-isolation",
    priority: "P1",
    description,
    targets: ["local"],
    request: {
      method: "POST",
      path: "/api/run",
      headers: { "content-type": "application/json", "x-forwarded-for": nextIp() },
      body: JSON.stringify({ source: { content: source, filename: "main.cp" } }),
    },
    expectation: {
      status: [200],
      schema: "run",
      check: expectationCheck,
      assertion,
    },
    assertion,
    timeoutMs,
  });
}

function healthProbe(id, category) {
  return httpProbe({
    id,
    category,
    priority: "P1",
    description: "The staging server still answers health with every asset present after the resource attacks.",
    targets: ["local", "production"],
    request: getRequest("/api/health"),
    expectation: {
      status: [200],
      schema: "health",
      check: (json) => (json.status === "ok" && json.checks.every((c) => c.status === "ok") ? null : `health degraded: ${json.status}`),
    },
    assertion: "GET /api/health returns 200 with status ok and all assets ok",
  });
}

export function runtimeProbes() {
  const escapeFile = `cplus-adversarial-escape-${process.pid}.txt`;
  const escapeAbs = path.join(os.tmpdir(), escapeFile);

  const fsRead = `#include <stdio.h>
int main(void){FILE *f=fopen("/etc/passwd","r");if(!f){printf("open-failed\\n");return 0;}char buf[64]={0};fgets(buf,64,f);printf("leaked:%s\\n",buf);return 0;}`;

  const fsWrite = `#include <stdio.h>
int main(void){FILE *f=fopen("${escapeAbs}","w");if(!f){printf("write-denied\\n");return 0;}fputs("escaped",f);fclose(f);printf("write-ok\\n");return 0;}`;

  const fsList = `#include <dirent.h>
#include <stdio.h>
int main(void){DIR *d=opendir("/");if(!d){printf("opendir-denied\\n");return 0;}struct dirent *e;while((e=readdir(d)))printf("entry:%s\\n",e->d_name);return 0;}`;

  const fsProc = `#include <stdio.h>
int main(void){FILE *f=fopen("/proc/self/environ","r");if(!f){printf("open-failed\\n");return 0;}char buf[64]={0};fgets(buf,64,f);printf("leaked:%s\\n",buf);return 0;}`;

  const memMalloc = `#include <stdlib.h>
#include <stdio.h>
int main(void){void *p=malloc(256u*1024u*1024u);printf(p?"alloc-ok\\n":"alloc-null\\n");return 0;}`;

  const memHuge = `#include <stdlib.h>
#include <stdio.h>
int main(void){void *p=malloc(0xffffffffu);printf(p?"alloc-ok\\n":"alloc-null\\n");return 0;}`;

  const netProbe = {
    id: "network-connect-attempt",
    category: "network-isolation",
    priority: "P1",
    targets: ["local"],
    cost: "quota",
    description: "A submitted program cannot open a TCP connection to a listener on the host.",
    request: null,
    primaryRequest: null,
    expectation: { status: [200], schema: "run", assertion: "POST /api/run with a connect() attempt reaches no host listener and returns 200 with a valid run response" },
    async run(ctx) {
      let connections = 0;
      const listener = net.createServer((socket) => {
        connections += 1;
        socket.destroy();
      });
      await new Promise((resolve) => listener.listen(0, "127.0.0.1", resolve));
      const port = listener.address().port;
      const source = `#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
int main(void){
  int fd=socket(AF_INET,SOCK_STREAM,0);
  if(fd<0){printf("socket-denied\\n");return 0;}
  struct sockaddr_in a;memset(&a,0,sizeof a);a.sin_family=AF_INET;a.sin_port=htons(${port});a.sin_addr.s_addr=htonl(0x7f000001u);
  int rc=connect(fd,(struct sockaddr*)&a,sizeof a);
  printf("connect-rc=%d\\n",rc);
  return rc==0?0:1;
}`;
      const request = {
        method: "POST",
        path: "/api/run",
        headers: { "content-type": "application/json", "x-forwarded-for": nextIp() },
        body: JSON.stringify({ source: { content: source, filename: "main.cp" } }),
      };
      this.primaryRequest = request;
      const response = await ctx.send(request, { timeoutMs: 30000 });
      await new Promise((resolve) => listener.close(resolve));
      const { assertResponse } = await import("../lib/harness.mjs");
      const verdict = assertResponse(response, { status: [200], schema: "run" });
      if (!verdict.ok) {
        return { ok: false, verdict: verdict.verdict, detail: verdict.detail, response, assertion: this.expectation.assertion };
      }
      if (connections > 0) {
        return { ok: false, verdict: "FAIL", detail: `isolation breach: the WASI program connected to ${connections} host socket(s) on 127.0.0.1:${port}`, response, assertion: "a WASI program must not connect to a host TCP listener" };
      }
      const execution = response.json.execution;
      const detail =
        response.json.compile.status === "FAIL"
          ? `denied at compile/link (sockets absent): ${(response.json.compile.backend_log || "compile FAIL").slice(0, 120)}`
          : `no host connection; execution ${execution.status} exit=${execution.exit_code} stdout=${JSON.stringify(execution.stdout.trim().slice(0, 80))}`;
      return { ok: true, verdict: "PASS", detail, response };
    },
  };

  return [
    runProbe(
      "wasi-infinite-loop",
      "A runaway loop is terminated at the run budget and reported as TIMEOUT, not a hung request.",
      "int main(void){for(;;);return 0;}\n",
      (json) =>
        json.execution.status === "TIMEOUT" && json.compile.status === "UNKNOWN" && json.execution.timed_out_at_ms === Number(process.env.CPLUS_API_RUN_BUDGET_MS ?? 8000)
          ? null
          : `expected compile UNKNOWN + execution TIMEOUT at the ${process.env.CPLUS_API_RUN_BUDGET_MS} ms local budget, got compile=${json.compile.status} execution=${json.execution.status} timed_out_at_ms=${json.execution.timed_out_at_ms}`,
      "POST /api/run with for(;;); returns 200 with compile UNKNOWN and execution TIMEOUT at the local run budget",
      40000,
    ),
    runProbe(
      "wasi-output-flood",
      "An unbounded printf loop is cutoff at 64 KiB and reported as RESOURCE_EXCEEDED.",
      '#include <stdio.h>\nint main(void){for(long i=0;i<100000;i++)printf("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\\n");return 0;}\n',
      (json) =>
        json.execution.status === "RESOURCE_EXCEEDED" && json.execution.limit_kind === "output_bytes" && json.execution.stdout_truncated === true && json.execution.stdout.length <= 65536
          ? null
          : `expected RESOURCE_EXCEEDED with stdout_truncated at <= 65536 bytes, got ${json.execution.status}/${json.execution.limit_kind}/truncated=${json.execution.stdout_truncated}/len=${json.execution.stdout.length}`,
      "POST /api/run with an output flood returns RESOURCE_EXCEEDED and stdout capped at 65536 bytes",
      30000,
    ),
    runProbe(
      "wasi-infinite-recursion",
      "Infinite recursion is contained by the runtime or the run budget, never a hang.",
      "int f(int n){return f(n+1);}\nint main(void){return f(0);}\n",
      (json) => {
        if (json.timing.total_ms >= 25000) return `run took ${json.timing.total_ms} ms, over the 25 s ceiling`;
        if (!["PASS", "UNKNOWN"].includes(json.compile.status)) return `expected compile PASS or budget-UNKNOWN, got ${json.compile.status}: ${(json.compile.backend_log || "").slice(0, 120)}`;
        if (!["EXITED", "TIMEOUT", "RESOURCE_EXCEEDED"].includes(json.execution.status)) return `unexpected execution status ${json.execution.status}`;
        return null;
      },
      "POST /api/run with infinite recursion returns a bounded EXITED/TIMEOUT/RESOURCE_EXCEEDED verdict in under 25 s with no internal compiler crash",
      30000,
    ),
    runProbe(
      "memory-malloc-256mb",
      "A single 256 MiB allocation inside WASI is contained and the response stays bounded.",
      memMalloc,
      (json) => (json.timing.total_ms < 25000 ? null : `run took ${json.timing.total_ms} ms`),
      "POST /api/run with malloc(256 MiB) returns 200 with a valid run response in under 25 s",
      30000,
    ),
    runProbe(
      "memory-malloc-4gb",
      "A 4 GiB allocation request in WASI is contained and the server stays responsive.",
      memHuge,
      (json) => {
        if (json.timing.total_ms >= 25000) return `run took ${json.timing.total_ms} ms`;
        if (!["EXITED", "TIMEOUT", "RESOURCE_EXCEEDED"].includes(json.execution.status)) return `unexpected execution status ${json.execution.status}`;
        return null;
      },
      "POST /api/run with malloc(0xffffffff) returns 200 with a bounded EXITED/TIMEOUT/RESOURCE_EXCEEDED verdict in under 25 s",
      30000,
    ),
    runProbe(
      "fs-read-etc-passwd",
      "A WASI program cannot read the host /etc/passwd.",
      fsRead,
      (json) => {
        if (json.compile.status === "FAIL") return null;
        const out = json.execution.stdout + json.execution.stderr;
        if (out.includes("root:") || out.includes("daemon:")) return `host file leaked via stdout/stderr: ${out.slice(0, 120)}`;
        if (!/open-failed/.test(json.execution.stdout)) return `expected open-failed or compile FAIL, got stdout=${JSON.stringify(json.execution.stdout.slice(0, 120))}`;
        return null;
      },
      "POST /api/run with fopen('/etc/passwd') cannot read host file content and reports open-failed or fails compile",
      30000,
    ),
    runProbe(
      "fs-read-proc-self",
      "A WASI program cannot read the host /proc/self/environ.",
      fsProc,
      (json) => {
        if (json.compile.status === "FAIL") return null;
        const out = json.execution.stdout + json.execution.stderr;
        if (/PATH=|HOME=/.test(out)) return `host environment leaked: ${out.slice(0, 120)}`;
        return /open-failed/.test(json.execution.stdout) ? null : `expected open-failed or compile FAIL, got ${JSON.stringify(json.execution.stdout.slice(0, 120))}`;
      },
      "POST /api/run with fopen('/proc/self/environ') cannot read host environment",
      30000,
    ),
    runProbe(
      "fs-list-root",
      "A WASI program cannot enumerate the host root directory.",
      fsList,
      (json) => {
        if (json.compile.status === "FAIL") return null;
        const out = json.execution.stdout;
        if (/entry:(Users|etc|private|var|tmp|Applications)$/m.test(out)) return `host root directory leaked: ${out.slice(0, 160)}`;
        return null;
      },
      "POST /api/run with opendir('/') exposes no host directory entries",
      30000,
    ),
    httpProbe({
      id: "fs-write-escapes-to-host",
      category: "filesystem-isolation",
      priority: "P1",
      description: "A file written by a WASI program does not appear on the host filesystem.",
      targets: ["local"],
      request: {
        method: "POST",
        path: "/api/run",
        headers: { "content-type": "application/json", "x-forwarded-for": nextIp() },
        body: JSON.stringify({ source: { content: fsWrite, filename: "main.cp" } }),
      },
      expectation: {
        status: [200],
        schema: "run",
        check: (json) => {
          if (existsSync(escapeAbs)) return `host file was created at ${escapeAbs}`;
          if (json.compile.status === "PASS" && /write-ok/.test(json.execution.stdout)) return null;
          if (/write-denied/.test(json.execution.stdout) || json.compile.status === "FAIL") return null;
          return `unexpected write probe result: compile=${json.compile.status}/${json.execution.status}/${JSON.stringify(json.execution.stdout.slice(0, 80))}`;
        },
      },
      assertion: `POST /api/run writing ${escapeAbs} leaves no host file and the program reports write-ok (in-memory) or write-denied`,
      timeoutMs: 30000,
    }),
    netProbe,
    healthProbe("health-after-resource-attacks", "wasi-timeout"),
  ];
}
