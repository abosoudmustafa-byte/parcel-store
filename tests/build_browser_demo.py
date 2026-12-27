"""Generate the static GitHub Pages demo from the original dashboard."""
from pathlib import Path

root = Path(__file__).resolve().parents[1]
dashboard = (root / "web/index.html").read_text(encoding="utf-8")
adapter = (root / "web/browser-demo.js").read_text(encoding="utf-8")
start = "async function api(path,options={}){"
assert dashboard.count(start) == 1
dashboard = dashboard.replace(start, start + "\n  return window.parcelDemo.request(path, options);\n  /* Native HTTP calls are not used in the static browser demo. */", 1)
assert dashboard.count("<script>") == 1
dashboard = dashboard.replace("<script>", "<script>\n" + adapter + "\n</script>\n<script>", 1)
assert dashboard.count("<main>") == 1
dashboard = dashboard.replace(
    "<main>",
    '<main>\n<div role="note" style="padding:12px 16px;margin-bottom:16px;border:1px solid #7c91dc;border-radius:10px;">'
    '<strong>Interactive browser demo</strong> · Sample data resets on refresh. '
    'The full C++ backend is available in the '
    '<a href="https://github.com/abosoudmustafa-byte/parcel-store" target="_blank" rel="noopener">GitHub repository</a>.'
    '</div>',
    1,
)
(root / "docs/index.html").write_text(dashboard, encoding="utf-8")
