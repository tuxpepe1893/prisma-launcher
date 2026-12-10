# macOS Release Signing & Homebrew Tap Guide

Prisma Launcher macOS releases are signed in GitHub Actions (`.github/workflows/release.yml`) using the **FINDEAT LTD** `Developer ID Application` certificate (`Developer ID Application: FINDEAT LTD (48R46AVQST)`) and distributed via this repository's built-in Homebrew tap (`Casks/prisma-launcher.rb`).

## Required GitHub Actions Secrets

Configure these secrets in **Settings -> Secrets and variables -> Actions** on `tuxpepe1893/prisma-launcher`:

| Secret | Required | Description |
| --- | --- | --- |
| `MACOS_CERT_P12_BASE64` | Yes | Base64-encoded `.p12` containing the `Developer ID Application: FINDEAT LTD (48R46AVQST)` certificate and private key |
| `MACOS_CERT_P12_PASSWORD` | Yes | Export passphrase for the `.p12` file |
| `MACOS_SIGN_IDENTITY` | Optional | Override signing identity string (defaults to `Developer ID Application: FINDEAT LTD (48R46AVQST)`) |

### Exporting the `.p12` Certificate on macOS

1. Open **Keychain Access** -> **login** -> **My Certificates**.
2. Select `Developer ID Application: FINDEAT LTD (48R46AVQST)` (expand to verify its private key is attached).
3. Export as `.p12` (`File -> Export Items...`) with a strong passphrase.
4. Encode cleanly to clipboard/stdout without line breaks:
   ```sh
   base64 -i Certificates.p12 | tr -d '\n'
   ```

## Optional Apple Notarization Secrets

If present, `.github/workflows/release.yml` automatically submits the signed `.zip` to Apple's notarization service (`xcrun notarytool submit --wait`), staples the ticket to `Prisma Launcher.app`, and re-archives the stapled bundle.

Option A — App Store Connect API Key (recommended):
- `APPLE_NOTARY_KEY_P8_BASE64`
- `APPLE_NOTARY_KEY_ID`
- `APPLE_NOTARY_ISSUER_ID`

Option B — Apple ID + App-Specific Password:
- `APPLE_ID`
- `APPLE_APP_SPECIFIC_PASSWORD`
- `APPLE_TEAM_ID` (e.g. `48R46AVQST`)

## Cutting a Signed Release

1. Update version numbers in `CMakeLists.txt` (`Launcher_VERSION_{MAJOR,MINOR,PATCH}`) if needed.
2. Push a semantic version tag matching `vX.Y.Z`:
   ```sh
   git tag v12.0.0
   git push origin v12.0.0
   ```
3. The `Signed macOS Release` workflow:
   - Runs `scripts/legal_audit.py`, cask checks, and full `ctest`
   - Builds Release, bundles all non-system libraries & license texts inside `Prisma Launcher.app`, signs inside-out with Hardened Runtime (`FINDEAT LTD`), verifies `codesign --verify --deep --strict`, and creates `dist/PrismaLauncher-<version>-macos-arm64.zip` + `.sha256`
   - Creates the GitHub Release and updates `Casks/prisma-launcher.rb` (opening a PR or uploading `proposed-cask` artifact).

## Installing / Updating via Homebrew

```sh
brew tap tuxpepe1893/prisma-launcher https://github.com/tuxpepe1893/prisma-launcher
brew trust tuxpepe1893/prisma-launcher
brew install --cask tuxpepe1893/prisma-launcher/prisma-launcher
```

Upgrade existing installs:

```sh
brew upgrade --cask prisma-launcher
```
