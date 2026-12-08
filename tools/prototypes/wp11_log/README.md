# WP11 log prototype (throwaway)

Invented data only. It answered whether the [ADR-13](../../../docs/design/architecture.md#adr-13) data set covers the debrief and diagnosis questions (S304). It is not firmware and not the final viewer.

```bash
cd tools/prototypes/wp11_log
python gen.py && python gen_traffic.py && python analyze.py && python build.py
```

Open the generated `wp11-prototype.html` in a browser at phone width. The generated CSV, JSON and HTML files are not kept in the repository.
