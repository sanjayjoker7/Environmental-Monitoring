"""
server.py
- WebSocket server for DHT11 IoT project
- Accepts messages in "temperature,humidity" format from ESP32
- Stores in MongoDB Atlas (iot_data.dht11_readings)
- Broadcasts to all connected clients
"""

import asyncio
import websockets
from pymongo import MongoClient
from datetime import datetime
import logging

logging.basicConfig(level=logging.INFO)

# ========================
# MongoDB Atlas connection
# ========================
MONGO_URI = "mongodb+srv://sanjay:sanjaycharu@iot-cluster.u4k5ebu.mongodb.net/?retryWrites=true&w=majority&appName=IoT-Cluster"
DB_NAME = "iot_data"
COLLECTION = "dht11_readings"

# WebSocket settings
WS_HOST = "0.0.0.0"
WS_PORT = 5000

# MongoDB setup
try:
    client = MongoClient(MONGO_URI, serverSelectionTimeoutMS=5000)
    client.server_info()  # Test connection
    logging.info("✅ Connected to MongoDB Atlas")
except Exception as e:
    logging.error(f"❌ Could not connect to MongoDB Atlas: {e}")
    exit(1)

db = client[DB_NAME]
collection = db[COLLECTION]

# Track connected clients
connected_clients = set()

async def broadcast(message):
    """Send message to all connected WebSocket clients."""
    if connected_clients:
        await asyncio.gather(*(ws.send(message) for ws in connected_clients))

async def handler(websocket):
    """Handle incoming WebSocket messages from IoT devices."""
    client_ip = websocket.remote_address[0]
    logging.info(f"🔌 Client connected: {client_ip}")
    connected_clients.add(websocket)
    try:
        async for message in websocket:
            logging.info(f"📩 Received from {client_ip}: {message}")
            # Store in MongoDB
            try:
                temp, hum = map(float, message.strip().split(","))
                doc = {
                    "temperature": temp,
                    "humidity": hum,
                    "timestamp": datetime.utcnow()
                }
                collection.insert_one(doc)
                logging.info(f"💾 Inserted into MongoDB: {doc}")
            except Exception as e:
                logging.warning(f"⚠️ Failed to parse/store message '{message}': {e}")
            # Broadcast to all clients
            await broadcast(message)
    except websockets.ConnectionClosed:
        logging.info(f"❌ Client disconnected: {client_ip}")
    finally:
        connected_clients.remove(websocket)

async def main():
    logging.info(f"🚀 Starting WebSocket server at ws://{WS_HOST}:{WS_PORT}")
    async with websockets.serve(handler, WS_HOST, WS_PORT):
        await asyncio.Future()  # run forever

if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        logging.info("🛑 Server stopped by user")
