/**
 * Mock API Server para Testes
 * Simula backend que recebe dados do ESP32
 */

const http = require('http');

const receivedCounts = [];
let lastDeviceStatus = null;

const server = http.createServer((req, res) => {
  // CORS
  res.setHeader('Access-Control-Allow-Origin', '*');
  res.setHeader('Access-Control-Allow-Methods', 'GET, POST, OPTIONS');
  res.setHeader('Access-Control-Allow-Headers', 'Content-Type, Authorization');

  if (req.method === 'OPTIONS') {
    res.writeHead(200);
    res.end();
    return;
  }

  // POST /api/count - Receber contagens
  if (req.method === 'POST' && req.url === '/api/count') {
    let body = '';
    
    req.on('data', chunk => {
      body += chunk.toString();
    });
    
    req.on('end', () => {
      try {
        const data = JSON.parse(body);
        
        console.log('📊 Count received:', {
          device_id: data.device_id,
          count: data.count,
          timestamp: data.timestamp,
          is_cached: data.is_cached
        });
        
        receivedCounts.push({
          ...data,
          received_at: new Date().toISOString()
        });
        
        lastDeviceStatus = {
          device_id: data.device_id,
          last_count: data.count,
          last_seen: new Date().toISOString()
        };
        
        res.writeHead(200, { 'Content-Type': 'application/json' });
        res.end(JSON.stringify({
          success: true,
          message: 'Count received',
          device_id: data.device_id,
          count: data.count,
          server_time: new Date().toISOString()
        }));
      } catch (error) {
        console.error('❌ Error parsing request:', error);
        res.writeHead(400, { 'Content-Type': 'application/json' });
        res.end(JSON.stringify({
          success: false,
          error: 'Invalid JSON'
        }));
      }
    });
    return;
  }

  // GET /api/counts - Listar contagens recebidas
  if (req.method === 'GET' && req.url === '/api/counts') {
    res.writeHead(200, { 'Content-Type': 'application/json' });
    res.end(JSON.stringify({
      success: true,
      total: receivedCounts.length,
      counts: receivedCounts
    }));
    return;
  }

  // GET /api/status - Status do servidor
  if (req.method === 'GET' && req.url === '/api/status') {
    res.writeHead(200, { 'Content-Type': 'application/json' });
    res.end(JSON.stringify({
      success: true,
      status: 'running',
      total_counts_received: receivedCounts.length,
      last_device: lastDeviceStatus,
      uptime: process.uptime()
    }));
    return;
  }

  // GET /health - Health check
  if (req.method === 'GET' && req.url === '/health') {
    res.writeHead(200, { 'Content-Type': 'application/json' });
    res.end(JSON.stringify({
      status: 'ok',
      timestamp: new Date().toISOString()
    }));
    return;
  }

  // 404
  res.writeHead(404, { 'Content-Type': 'application/json' });
  res.end(JSON.stringify({
    success: false,
    error: 'Not found'
  }));
});

const PORT = process.env.PORT || 3000;

server.listen(PORT, () => {
  console.log('🚀 Mock API Server running');
  console.log(`📡 Listening on port ${PORT}`);
  console.log(`🔗 Endpoints:`);
  console.log(`   POST http://localhost:${PORT}/api/count`);
  console.log(`   GET  http://localhost:${PORT}/api/counts`);
  console.log(`   GET  http://localhost:${PORT}/api/status`);
  console.log(`   GET  http://localhost:${PORT}/health`);
});
