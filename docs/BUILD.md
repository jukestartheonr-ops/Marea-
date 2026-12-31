# Build

## Docker (recommended)

```bash
docker build -f Dockerfile.sdk -t marea-sdk .
docker run --rm -v "$PWD:/w" -w /w marea-sdk make release
