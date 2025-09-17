import { WebSocketServer } from "ws";

const wss = new WebSocketServer({ port: 8081, host: "0.0.0.0" })

const sensors = new Set()
const consumers = new Set()

wss.on('connection', (ws) => {
  console.log('New client connected');

  ws.on('message', (message) => {
    const data = JSON.parse(message);
    console.log("Received message:", data);

    if (data.connection == "sensor") sensors.add(ws)
    if (data.connection == "consumer") consumers.add(ws)

    if (data.source && data.source == "sensor") {
      consumers.forEach((client) => {
        client.send(JSON.stringify(data))
      })
    }
  });

  ws.on('close', () => {
    sensors.delete(ws)
    consumers.delete(ws)
    console.log('Client disconnected');
  });

});

