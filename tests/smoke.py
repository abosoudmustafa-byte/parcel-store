"""Exercise the real C++ HTTP service and demo session isolation."""
import http.cookiejar
import json
import os
import time
import urllib.request

base = os.environ.get("PARCEL_URL", "http://127.0.0.1:8080")


def browser():
    return urllib.request.build_opener(
        urllib.request.HTTPCookieProcessor(http.cookiejar.CookieJar())
    )


def request(client, path, data=None):
    payload = None if data is None else json.dumps(data).encode()
    req = urllib.request.Request(
        base + path, data=payload, headers={"Content-Type": "application/json"}
    )
    with client.open(req, timeout=10) as response:
        return response.read()


def api(client, path, data=None):
    return json.loads(request(client, "/api/" + path, data))


a, b = browser(), browser()
for attempt in range(30):
    try:
        assert json.loads(request(a, "/health"))["ok"]
        break
    except OSError:
        if attempt == 29:
            raise
        time.sleep(1)

assert b"Parcel" in request(a, "/")
assert b"Parcel" in request(b, "/")
initial = api(a, "state")
assert len(initial["products"]) == 6 and not initial["cart"]
code = initial["products"][0]["code"]
assert api(a, "add", {"code": code, "qty": 2})["ok"]
assert api(a, "state")["cart"][0]["qty"] == 2
assert not api(b, "state")["cart"]
assert api(a, "undo", {})["ok"]
assert not api(a, "state")["cart"]
assert api(a, "add", {"code": code, "qty": 1})["ok"]
assert api(a, "checkout", {"customer": "Demo Customer"})["ok"]
assert api(a, "state")["orders"][0]["status"] == "Pending"
for status in ("Packed", "Shipped", "Delivered"):
    assert api(a, "process", {})["ok"]
    assert api(a, "state")["orders"][0]["status"] == status
assert not api(b, "state")["orders"]
assert api(a, "product", {"name": "Demo Product", "price": 25, "stock": 5})["ok"]
assert len(api(a, "state")["products"]) == 7
assert len(api(b, "state")["products"]) == 6
assert not api(a, "add", {"code": code, "qty": 999999})["ok"]
print("Parcel HTTP smoke tests passed.")
