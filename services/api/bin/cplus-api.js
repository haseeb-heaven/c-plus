#!/usr/bin/env node
import { loadConfig } from "../src/config.js";
import { createServer } from "../src/server.js";

const args = process.argv.slice(2);
const options = {};
for (let index = 0; index < args.length; index += 1) {
  const arg = args[index];
  if (arg === "--port") options.port = Number.parseInt(args[++index], 10);
  else if (arg === "--host") options.host = args[++index];
  else if (arg === "--toolchain") options.toolchain = args[++index];
  else if (arg === "--help" || arg === "-h") {
    process.stdout.write(
      "usage: cplus-api [--host 127.0.0.1] [--port 8080] [--toolchain path/to/c+]\n" +
        "\n" +
        "environment:\n" +
        "  CPLUS_API_KEYS   comma-separated bearer keys; unset means dev mode (loopback only)\n" +
        "  CPLUS_API_HOST   bind address (default 127.0.0.1)\n" +
        "  CPLUS_API_PORT   bind port (default 8080)\n" +
        "  CPLUS_API_TOOLCHAIN  path to the c+ binary (default <repo>/build/c+)\n" +
        "  CPLUS_API_EXECUTION  sandboxed | local | disabled (default: sandboxed when available, else loopback local)\n" +
        "  CPLUS_API_SANDBOX    path to the Linux sandbox helper (default <service>/bin/cplus-sandbox)\n",
    );
    process.exit(0);
  }
}

const config = loadConfig(options);
const server = createServer(config);

server.listen(config.port, config.host, () => {
  const address = server.address();
  process.stdout.write(`cplus-api listening on http://${address.address}:${address.port} (auth: ${config.authMode})\n`);
  process.stdout.write(`toolchain: ${config.toolchain}\n`);
});

for (const signal of ["SIGINT", "SIGTERM"]) {
  process.on(signal, () => {
    server.close(() => process.exit(0));
    setTimeout(() => process.exit(0), 2000).unref();
  });
}
