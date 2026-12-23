/*
 * Browser module worker entry for the C+ pipeline (see sandbox.js).
 * The same protocol is implemented by node-worker.mjs.
 */
import { runPipeline } from '../pipeline.js';

self.onmessage = function (event) {
  const message = event.data;
  if (!message || message.type !== 'job') return;
  runPipeline(message.payload, {
    onStage: function (stage, info) {
      self.postMessage({ type: 'stage', stage: stage, info: info });
    }
  }).then(function (result) {
    self.postMessage({ type: 'result', result: result });
  }, function (error) {
    self.postMessage({
      type: 'fatal',
      message: error && error.message ? error.message : String(error)
    });
  });
};
