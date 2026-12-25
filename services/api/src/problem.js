const PROBLEM_BASE = "urn:cplus:problem:";

export class ApiError extends Error {
  constructor({ status, slug, title, detail, retryable = false, errors = null, retryAfterSeconds = null }) {
    super(detail);
    this.status = status;
    this.slug = slug;
    this.title = title;
    this.detail = detail;
    this.retryable = retryable;
    this.errors = errors;
    this.retryAfterSeconds = retryAfterSeconds;
  }

  toJSON(requestId) {
    const body = {
      type: PROBLEM_BASE + this.slug,
      title: this.title,
      status: this.status,
      detail: this.detail,
      instance: requestId,
      request_id: requestId,
      retryable: this.retryable,
    };
    if (this.errors && this.errors.length > 0) body.errors = this.errors;
    return body;
  }
}

export const problems = {
  invalidJson: (detail) =>
    new ApiError({ status: 400, slug: "invalid-json", title: "Request body is not valid JSON", detail }),
  unauthenticated: () =>
    new ApiError({
      status: 401,
      slug: "unauthenticated",
      title: "Authentication required",
      detail: "Provide a tenant API key as `Authorization: Bearer <key>`.",
    }),
  forbidden: (detail) =>
    new ApiError({ status: 403, slug: "forbidden", title: "Request not permitted for this key", detail }),
  tooLarge: (detail, errors = null) =>
    new ApiError({ status: 413, slug: "payload-too-large", title: "Request exceeds the size limit", detail, errors }),
  unsupportedMediaType: () =>
    new ApiError({
      status: 415,
      slug: "unsupported-media-type",
      title: "Unsupported media type",
      detail: "Request bodies must be `application/json`.",
    }),
  unprocessable: (errors) =>
    new ApiError({
      status: 422,
      slug: "unprocessable-request",
      title: "Request violates the contract",
      detail: "One or more fields are invalid. Correct them and retry; this is never a verdict about the program.",
      errors,
    }),
  rateLimited: (detail, retryAfterSeconds = 1) =>
    new ApiError({
      status: 429,
      slug: "rate-limited",
      title: "Too many requests in flight",
      detail,
      retryable: true,
      retryAfterSeconds,
    }),
  compileRateLimited: (detail, retryAfterSeconds = 1) =>
    new ApiError({
      status: 429,
      slug: "compile-rate-limited",
      title: "Compile rate limit exceeded",
      detail,
      retryable: true,
      retryAfterSeconds,
    }),
  executionRateLimited: (detail, retryAfterSeconds = 1) =>
    new ApiError({
      status: 429,
      slug: "execution-rate-limited",
      title: "Execution rate limit exceeded",
      detail,
      retryable: true,
      retryAfterSeconds,
    }),
  concurrencyLimited: (limit, retryAfterSeconds = 1) =>
    new ApiError({
      status: 429,
      slug: "concurrency-limited",
      title: "This instance is running its full share of jobs",
      detail: `this function instance is already running ${limit} jobs; retry shortly. Other instances hold their own counters.`,
      retryable: true,
      retryAfterSeconds,
    }),
  notFound: () =>
    new ApiError({
      status: 404,
      slug: "artifact-not-found",
      title: "No such artifact",
      detail: "The artifact id was not issued by this service, or the artifact has been reclaimed.",
    }),
  gone: () =>
    new ApiError({
      status: 410,
      slug: "artifact-expired",
      title: "Artifact expired",
      detail: "Artifacts are retained for a fixed TTL. Compile again to obtain a new id.",
    }),
  workerUnavailable: (detail) =>
    new ApiError({
      status: 503,
      slug: "worker-unavailable",
      title: "Compiler worker unavailable",
      detail,
      retryable: false,
    }),
  internal: (detail) =>
    new ApiError({ status: 500, slug: "internal-error", title: "Internal service error", detail, retryable: true }),
};
