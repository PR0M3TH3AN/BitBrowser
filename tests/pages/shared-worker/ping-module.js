// K1.1 (b, c): the same as a module, with an import so the module graph is fetched too.
import { answer } from "./ping-answer.js";
onconnect = (event) => {
  const port = event.ports[0];
  port.onmessage = (message) => {
    if (message.data === "ping") {
      port.postMessage(answer);
    }
  };
  port.start();
};
