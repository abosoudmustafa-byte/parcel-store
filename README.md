# Parcel | Online Order Processing System

Parcel is a full-stack educational e-commerce and order-management project. It demonstrates how classic data structures and algorithms can power a real web application, with a C++ backend and a responsive browser dashboard.

**[Try the interactive browser demo](https://abosoudmustafa-byte.github.io/parcel-store/)** — GitHub Pages hosts the original interface with a JavaScript simulation of the C++ API. Catalog, cart, undo, checkout, order processing and analytics run in your browser. Demo data is temporary and resets on refresh; no real purchases or personal information are needed. Run the Docker version below to experience the original C++ backend.

## Features

- Product catalog, inventory tracking, search and sorting
- Shopping cart, quantity updates and undo
- Checkout and customer order history
- FIFO order processing: Pending → Packed → Shipped → Delivered
- Dashboard, best-selling products and CSV export
- Persistent local data and isolated, temporary cloud-demo sessions

## Technology

| Layer | Technology |
| --- | --- |
| Backend | C++17, Qt 6 Core, cpp-httplib |
| Frontend | HTML, CSS, JavaScript |
| Storage | Text files (local); in-memory sessions (public demo) |
| Deployment | Docker, Docker Compose, Render |
| Quality | GitHub Actions, HTTP smoke tests |

## Architecture

```mermaid
flowchart LR
    UI[Browser dashboard] -->|HTTP / JSON| API[C++ HTTP server]
    API --> Store[Store business logic]
    Store --> DS[Custom data structures]
    Store --> Data[Local files or isolated demo memory]
```

### Data structures and algorithms

| Structure / algorithm | Purpose |
| --- | --- |
| Dynamic array | Product catalog and query results |
| Linked list | Cart, orders, and order line items |
| Stack | Undo cart changes (LIFO) |
| Queue | Process orders in first-in, first-out order |
| Binary search | Find a product using its code |
| Merge sort | Sort products, orders, and sales |

## Quick start

Install and start Docker Desktop (or Docker Engine with the Compose plugin).

```bash
docker compose up --build -d --wait
```

Open [http://localhost:8080](http://localhost:8080). On Windows, you can also double-click `Start.cmd`.

```bash
docker compose logs -f store
docker compose stop
```

The local server is bound to localhost. The named Docker volume preserves catalog and order data between restarts; avoid deleting the volume if you want to keep that data.

## Deploy a live demo

### Free browser demo (no server)

GitHub Pages can serve the `docs/` folder from the `main` branch. This demo uses a client-side API simulator in `web/browser-demo.js` and the same dashboard. It does not run the native C++ backend on the hosting server.

### Full-stack Docker demo

Render supports Docker repositories. Connect this GitHub repository to a Render Web Service (or use the included Blueprint, `render.yaml`). Choose the free plan, Docker runtime, and set `DEMO_MODE=1`, `PORT=8080`, and health check path `/health`. Render supplies a public HTTPS URL after a successful deployment.

**Demo only:** Each browser session starts with six sample products. Sessions are temporary and isolated, expire after 30 minutes of inactivity, and may reset on a server restart or when capacity is reached. Use fictional customer names. The demo is not a production e-commerce platform and does not handle payments.

The free hosting plan may take time to wake after inactivity. See [Render's free-plan limitations](https://render.com/docs/free).

## Project layout

```text
parcel-store/
├── src/                 # HTTP server and store logic
├── include/             # Classes and custom data structures
├── web/                 # Browser dashboard
├── tests/               # Automated smoke tests
├── docs/                # Additional documentation
├── .github/workflows/   # Docker build and smoke-test CI
├── Dockerfile
├── compose.yaml
├── render.yaml
└── Start.cmd
```

## API

| Method | Endpoint | Purpose |
| --- | --- | --- |
| GET | /health | Health check |
| GET | /api/state | Products, cart, orders and analytics |
| POST | /api/add | Add item to cart |
| POST | /api/setqty | Set quantity; zero removes item |
| POST | /api/undo | Undo cart change |
| POST | /api/checkout | Place order |
| POST | /api/process | Advance next order |
| POST | /api/product | Add product |

## Tests

The CI workflow builds the Docker image, runs the service in demo mode, and tests the HTTP API including independent visitor sessions. To run the same checks locally:

```bash
docker build -t parcel-store .
docker run --rm -d --name parcel-demo -p 127.0.0.1:8080:8080 -e DEMO_MODE=1 parcel-store
python tests/smoke.py
docker stop parcel-demo
```

Stop any existing local container using port 8080 before running the demo test.

## Usage

This repository is an educational portfolio project. No open-source license has been selected yet.
