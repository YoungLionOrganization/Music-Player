# Run the plugin catalog

The developer portal accepts ZIP submissions. Include `manifest.json` and the entry file at the paths declared in the manifest. Moderators download submissions from Django admin and change their state to Published, Rejected, or Withdrawn. The application reads an Ed25519-signed index and verifies package digests before unpacking.

## Local deployment

From the project directory, generate a signing key and export its public key.

```sh
openssl genpkey -algorithm Ed25519 -out catalog/signing.pem
openssl pkey -in catalog/signing.pem -pubout -out catalog/public.pem
```

Give the web container's service user read access to the private key. Keep both the private key and the database credentials out of source control. Set `POSTGRES_PASSWORD` and `CATALOG_SECRET_KEY` to independent random values. Set `CATALOG_DEBUG=1` for loopback testing over HTTP.

```sh
docker compose -f catalog/compose.yaml up --build -d
docker compose -f catalog/compose.yaml exec web python -m django createsuperuser
```

Open the developer portal at `http://localhost:8000/` and sign up with a developer account. Submit a ZIP of the files in `plugins/compact`, with the files at the root of the archive. Approve the submission from `http://localhost:8000/admin/`.

In YoungLion, open **Plugins** and **Browse catalog**. Enter `http://localhost:8000/api/catalog/` and paste the public PEM. Refresh, select the approved entry, and confirm installation.

## Operating the server

For remote use, set `CATALOG_HOSTS` to the deployment hostname and put the loopback port behind a TLS reverse proxy. Keep debug mode off and route only trusted proxy traffic to the web container. Configure the proxy's request limit to accommodate the package size allowed by the portal.

Back up PostgreSQL and the packages volume together. Keep a separate encrypted backup of the signing key. Verify a restore by opening a known package, downloading the index, and checking its signature with the original public key. When rotating the key, publish the replacement public key through the same trusted channel used to distribute the first one. Clients must refresh with that key.
