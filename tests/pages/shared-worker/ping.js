// K1.1 (a): a ten-line classic SharedWorker that answers a ping on each port.
onconnect = (event) => {
  const port = event.ports[0];
  port.onmessage = (message) => {
    if (message.data === "ping") {
      port.postMessage("pong");
    }
  };
  port.start();
};
