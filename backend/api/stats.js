// Vercel Serverless Function - Estatísticas para dashboard

let counts = [];
let devices = {};

export default async function handler(req, res) {
  res.setHeader('Access-Control-Allow-Origin', '*');
  res.setHeader('Access-Control-Allow-Methods', 'GET, OPTIONS');
  res.setHeader('Access-Control-Allow-Headers', 'Content-Type');

  if (req.method === 'OPTIONS') {
    return res.status(200).end();
  }

  if (req.method === 'GET') {
    const { device_id } = req.query;

    if (!device_id && Object.keys(devices).length === 0) {
      return res.status(200).json({
        success: true,
        message: 'No devices registered yet',
        total_counts: 0,
        devices_count: 0
      });
    }

    // Se especificar device_id, retornar stats daquele device
    const targetDevice = device_id || Object.keys(devices)[0];
    const device = devices[targetDevice];

    if (!device) {
      return res.status(404).json({
        success: false,
        error: 'Device not found'
      });
    }

    // Calcular contagens de hoje
    const today = new Date();
    today.setHours(0, 0, 0, 0);
    const todayTimestamp = Math.floor(today.getTime() / 1000);

    const todayCounts = counts.filter(c => 
      c.device_id === targetDevice && 
      c.timestamp >= todayTimestamp
    );

    const syncedCounts = counts.filter(c => 
      c.device_id === targetDevice && 
      !c.is_cached
    );

    return res.status(200).json({
      success: true,
      device_id: targetDevice,
      device_name: device.name,
      total_count: device.total_counts || 0,
      today_count: todayCounts.length,
      synced_count: syncedCounts.length,
      unsynced_count: counts.filter(c => c.device_id === targetDevice && c.is_cached).length,
      firmware_version: device.firmware_version,
      first_seen: device.first_seen,
      last_seen: device.last_seen,
      server_time: new Date().toISOString()
    });
  }

  return res.status(405).json({ error: 'Method not allowed' });
}
