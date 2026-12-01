# IoT weather server (MQTT + InfluxDB + Grafana)

```
ESP32 --MQTT--> Mosquitto --> Telegraf --> InfluxDB --> Grafana
                 :1883                      :8086       :3000
```

## Start
1. Install Docker Desktop and start it.
2. Open a terminal in this folder (`server`).
3. First time only: copy `.env.example` to `.env` and choose passwords.
4. Run:
   ```
   docker compose up -d
   ```
5. Open http://localhost:3000 and log in with GRAFANA_USER / GRAFANA_PASSWORD from `.env`.
   Dashboard: **IoT -> Vejr Viborg**.

## Test without the ESP32
```
docker exec mosquitto mosquitto_pub -t vejr/viborg -m "{\"sted\":\"viborg\",\"dt\":1764244800,\"temp\":1.39,\"humidity\":90,\"clouds\":34,\"wind\":4.74,\"wind_retning\":102}"
```

## Useful commands
| Command | What it does |
|---|---|
| `docker compose ps` | Show running containers |
| `docker compose logs telegraf` | See if data is arriving |
| `docker compose down` | Stop everything (data is kept) |
| `docker compose down -v` | Stop and DELETE all data |

## Files
| File | Job |
|---|---|
| `docker-compose.yml` | Starts the 4 programs |
| `mosquitto/mosquitto.conf` | MQTT broker settings |
| `telegraf/telegraf.conf` | MQTT -> InfluxDB |
| `grafana/provisioning/` | Connects Grafana to InfluxDB automatically |
| `grafana/dashboards/vejr.json` | The weather dashboard |
| `.env` | Passwords (not on GitHub) |
