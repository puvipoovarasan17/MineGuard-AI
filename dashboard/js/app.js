// Initialize Real-Time Telemetry Trend Chart
const ctx = document.getElementById('telemetryChart').getContext('2d');
const telemetryChart = new Chart(ctx, {
  type: 'line',
  data: {
    labels: ['10:00', '10:10', '10:20', '10:30', '10:40', '10:50', '11:00'],
    datasets: [
      {
        label: 'Methane CH4 (ppm)',
        data: [15, 18, 17, 19, 24, 18, 20],
        borderColor: '#06b6d4',
        tension: 0.3
      },
      {
        label: 'Carbon Monoxide CO (ppm)',
        data: [4, 5, 4, 6, 8, 5, 6],
        borderColor: '#f59e0b',
        tension: 0.3
      }
    ]
  },
  options: {
    responsive: true,
    scales: {
      y: { grid: { color: '#334155' } },
      x: { grid: { color: '#334155' } }
    }
  }
});

function sendRoverCommand(action) {
  console.log(`[ROVER DISPATCH] Command Sent: ${action}`);
  alert(`Transmitted LoRa Command -> ROVER01: ${action}`);
}
