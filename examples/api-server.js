# API Server Example (Node.js/Express)

Simple REST API endpoint to receive count data from the ESP32 device.

## Setup

```bash
npm install express body-parser
```

## Server Code

```javascript
const express = require('express');
const bodyParser = require('body-parser');

const app = express();
app.use(bodyParser.json());

// In-memory storage (use database in production)
const counts = [];
const devices = {};

// Single count endpoint
app.post('/api/count', (req, res) => {
    const { device_id, device_name, count, timestamp, is_cached, firmware_version } = req.body;
    
    console.log(`📊 Count received from ${device_id}: #${count}`);
    
    // Validate required fields
    if (!device_id || count === undefined) {
        return res.status(400).json({
            success: false,
            error: 'Missing required fields: device_id, count'
        });
    }
    
    // Store count
    const record = {
        device_id,
        device_name,
        count,
        timestamp,
        is_cached,
        firmware_version,
        received_at: new Date().toISOString()
    };
    
    counts.push(record);
    
    // Update device stats
    if (!devices[device_id]) {
        devices[device_id] = {
            name: device_name,
            firmware_version,
            first_seen: new Date().toISOString(),
            total_counts: 0
        };
    }
    devices[device_id].total_counts = count;
    devices[device_id].last_seen = new Date().toISOString();
    
    // Send success response
    res.json({
        success: true,
        message: 'Count received',
        device_id,
        count,
        server_time: new Date().toISOString()
    });
});

// Batch count endpoint
app.post('/api/count/batch', (req, res) => {
    const { device_id, device_name, batch_size, firmware_version, counts: batchCounts } = req.body;
    
    console.log(`📦 Batch received from ${device_id}: ${batch_size} counts`);
    
    if (!device_id || !batchCounts || !Array.isArray(batchCounts)) {
        return res.status(400).json({
            success: false,
            error: 'Missing required fields or invalid format'
        });
    }
    
    // Store all counts in batch
    batchCounts.forEach(item => {
        const record = {
            device_id,
            device_name,
            count: item.count,
            timestamp: item.timestamp,
            is_cached: true,
            firmware_version,
            received_at: new Date().toISOString()
        };
        counts.push(record);
    });
    
    // Update device stats
    if (!devices[device_id]) {
        devices[device_id] = {
            name: device_name,
            firmware_version,
            first_seen: new Date().toISOString(),
            total_counts: 0
        };
    }
    
    const lastCount = batchCounts[batchCounts.length - 1];
    devices[device_id].total_counts = lastCount.count;
    devices[device_id].last_seen = new Date().toISOString();
    
    res.json({
        success: true,
        message: 'Batch received',
        device_id,
        batch_size: batchCounts.length,
        server_time: new Date().toISOString()
    });
});

// Get device statistics
app.get('/api/devices', (req, res) => {
    res.json({
        success: true,
        devices: Object.keys(devices).map(id => ({
            device_id: id,
            ...devices[id]
        }))
    });
});

// Get counts for a device
app.get('/api/counts/:device_id', (req, res) => {
    const { device_id } = req.params;
    const deviceCounts = counts
        .filter(c => c.device_id === device_id)
        .sort((a, b) => b.count - a.count)
        .slice(0, 100); // Last 100 counts
    
    res.json({
        success: true,
        device_id,
        count: deviceCounts.length,
        data: deviceCounts
    });
});

// Health check
app.get('/health', (req, res) => {
    res.json({
        status: 'ok',
        timestamp: new Date().toISOString(),
        total_counts: counts.length,
        active_devices: Object.keys(devices).length
    });
});

// Start server
const PORT = process.env.PORT || 3000;
app.listen(PORT, () => {
    console.log(`🚀 API Server running on port ${PORT}`);
    console.log(`📡 Endpoint: http://localhost:${PORT}/api/count`);
});
```

## Usage

```bash
node server.js
```

## Test with curl

```bash
# Single count
curl -X POST http://localhost:3000/api/count \
  -H "Content-Type: application/json" \
  -d '{
    "device_id": "ZIPLINE_001",
    "device_name": "Zipline Counter",
    "count": 42,
    "timestamp": 123456789,
    "is_cached": false,
    "firmware_version": "1.0.0"
  }'

# Batch
curl -X POST http://localhost:3000/api/count/batch \
  -H "Content-Type: application/json" \
  -d '{
    "device_id": "ZIPLINE_001",
    "device_name": "Zipline Counter",
    "batch_size": 3,
    "firmware_version": "1.0.0",
    "counts": [
      {"count": 40, "timestamp": 123456789},
      {"count": 41, "timestamp": 123457890},
      {"count": 42, "timestamp": 123458991}
    ]
  }'

# Get device stats
curl http://localhost:3000/api/devices

# Get device counts
curl http://localhost:3000/api/counts/ZIPLINE_001
```

## Production Considerations

1. **Database**: Replace in-memory storage with PostgreSQL/MongoDB
2. **Authentication**: Add Bearer token validation
3. **Rate Limiting**: Implement rate limits per device
4. **Logging**: Use structured logging (Winston, Pino)
5. **Monitoring**: Add metrics and alerting
6. **HTTPS**: Use SSL/TLS certificates
7. **Validation**: Add comprehensive input validation
8. **Error Handling**: Implement proper error responses

## Deploy to Cloud

### Heroku
```bash
git init
git add .
git commit -m "Initial commit"
heroku create your-app-name
git push heroku main
```

### DigitalOcean/AWS
- Use PM2 for process management
- Configure reverse proxy (nginx)
- Set up SSL with Let's Encrypt
- Configure firewall rules

## Environment Variables

```bash
# .env file
PORT=3000
DATABASE_URL=postgresql://user:pass@host:5432/db
API_SECRET=your-secret-key
```
