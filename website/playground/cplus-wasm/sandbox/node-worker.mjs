/*
 * Node worker entry for the C+ browser pipeline (see sandbox.js).
 * The same protocol is implemented by browser-worker.js.
 */
import { parentPort } from 'node:worker_threads';
import { runPipeline } from '../pipeline.js';

parentPort.on('message', function (message) {
  if (!message || message.type !== 'job') return;
  runPipeline(message.payload, {
    onStage: function (stage, info) {
      parentPort.postMessage({ type: 'stage', stage: stage, info: info });
    }
  }).then(function (result) {
    parentPort.postMessage({ type: 'result', result: result });
  }, function (error) {
    parentPort.postMessage({
      type: 'fatal',
      message: error && error.message ? error.message : String(error)
    });
  });
});
