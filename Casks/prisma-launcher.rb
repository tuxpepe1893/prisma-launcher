cask "prisma-launcher" do
  version "12.0.0"
  sha256 "fd08caa1260a775a151b1e613615ed60ba03de05ab5056985ad8b3893ce06efe"

  url "https://github.com/tuxpepe1893/prisma-launcher/releases/download/v#{version}/PrismaLauncher-#{version}-macos-arm64.zip"
  name "Prisma Launcher"
  desc "Independent open-source launcher for the Horizon ecosystem"
  homepage "https://github.com/tuxpepe1893/prisma-launcher"

  livecheck do
    url :url
    strategy :github_latest
  end

  depends_on arch: :arm64
  depends_on macos: :ventura

  app "Prisma Launcher.app"

  zap trash: [
    "~/Library/Application Support/PrismaLauncher",
    "~/Library/Caches/io.github.tuxpepe1893.PrismaLauncher",
    "~/Library/Preferences/io.github.tuxpepe1893.PrismaLauncher.plist",
    "~/Library/Saved Application State/io.github.tuxpepe1893.PrismaLauncher.savedState",
  ]

  caveats <<~EOS
    Prisma Launcher builds are distributed unsigned (ad-hoc signed only, without an Apple Developer ID signature or notarization).
    On first launch, macOS Gatekeeper may block the app. To allow it:
      1. Open Prisma Launcher once from Applications (or run `open -a "Prisma Launcher"`), then dismiss the dialog.
      2. Open System Settings -> Privacy & Security, scroll to Security, and click "Open Anyway".
  EOS
end
