// Vercel Serverless Function - Receber contagens do ESP32

// In-memory storage (substituir por DB em produção)
let counts = [];
let devices = {};

export default async function handler(req, res) {
  // CORS headers
  res.setHeader('Access-Control-Allow-Origin', '*');
  res.setHeader('Access-Control-Allow-Methods', 'GET, POST, OPTIONS');
  res.setHeader('Access-Control-Allow-Headers', 'Content-Type, Authorization');

  if (req.method === 'OPTIONS') {
    return res.status(200).end();
  }

  if (req.method === 'POST') {
    const { device_id, device_name, count, timestamp, is_cached, firmware_version, batch_size, counts: batchCounts } = req.body;

    // Batch upload
    if (batch_size && batchCounts && Array.isArray(batchCounts)) {
      console.log(`📦 Batch received from ${device_id}: ${batch_size} counts`);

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

      return res.status(200).json({
        success: true,
        message: 'Batch received',
        device_id,
        batch_size: batchCounts.length,
        server_time: new Date().toISOString()
      });
    }

    // Single count
    if (!device_id || count === undefined) {
      return res.status(400).json({
        success: false,
        error: 'Missing required fields: device_id, count'
      });
    }

    console.log(`📊 Count received from ${device_id}: #${count}`);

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

    return res.status(200).json({
      success: true,
      message: 'Count received',
      device_id,
      count,
      server_time: new Date().toISOString()
    });
  }

  // GET - retornar últimas contagens
  if (req.method === 'GET') {
    const { device_id } = req.query;

    if (device_id) {
      const deviceCounts = counts
        .filter(c => c.device_id === device_id)
        .sort((a, b) => b.count - a.count)
        .slice(0, 100);

      return res.status(200).json({
        success: true,
        device_id,
        count: deviceCounts.length,
        data: deviceCounts
      });
    }

    return res.status(200).json({
      success: true,
      total_counts: counts.length,
      devices: Object.keys(devices).length
    });
  }

  return res.status(405).json({ error: 'Method not allowed' });
}
