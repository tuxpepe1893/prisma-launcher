cask "prisma-launcher" do
  version "12.0.0"
  sha256 :no_check

  url "https://github.com/tuxpepe1893/prisma-launcher/releases/download/v#{version}/PrismaLauncher-#{version}-macos-arm64.zip"
  name "Prisma Launcher"
  desc "Independent open-source launcher for the Horizon ecosystem"
  homepage "https://github.com/tuxpepe1893/prisma-launcher"

  livecheck do
    url :url
    strategy :github_latest
  end

  depends_on macos: ">= :ventura"
  depends_on arch: :arm64

  app "Prisma Launcher.app"

  zap trash: [
    "~/Library/Application Support/PrismaLauncher",
    "~/Library/Caches/io.github.tuxpepe1893.PrismaLauncher",
    "~/Library/Preferences/io.github.tuxpepe1893.PrismaLauncher.plist",
    "~/Library/Saved Application State/io.github.tuxpepe1893.PrismaLauncher.savedState",
  ]
end
