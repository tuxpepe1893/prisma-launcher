# typed: false
# frozen_string_literal: true

# Homebrew formula for installing Prisma Launcher on Linux.
class PrismaLauncher < Formula
  desc "Independent open-source launcher for the Horizon ecosystem"
  homepage "https://github.com/tuxpepe1893/prisma-launcher"
  url "https://github.com/tuxpepe1893/prisma-launcher/archive/refs/tags/v12.0.0.tar.gz"
  sha256 "19b27465e0606c0b4601055bda82b2060037d7c9ad046ded09b5a8dd946fec2c"
  license "GPL-3.0-only"
  head "https://github.com/tuxpepe1893/prisma-launcher.git", branch: "main"

  depends_on "cmake" => :build
  depends_on "extra-cmake-modules" => :build
  depends_on "ninja" => :build
  depends_on "openjdk@21" => :build
  depends_on "pkgconf" => :build
  depends_on "scdoc" => :build

  depends_on "cmark"
  depends_on "libarchive"
  depends_on :linux
  depends_on "qrencode"
  depends_on "qtbase"
  depends_on "qtimageformats"
  depends_on "qtnetworkauth"
  depends_on "qtsvg"
  depends_on "tomlplusplus"
  depends_on "zlib"

  def install
    java_home = formula_opt_prefix("openjdk@21")
    ENV["JAVA_HOME"] = java_home

    args = %W[
      -G Ninja
      -DBUILD_TESTING=OFF
      -DLauncher_ENABLE_JAVA_DOWNLOADER=OFF
      -DLauncher_BUILD_PLATFORM=linux-homebrew
      -DJava_JAVA_EXECUTABLE=#{java_home}/bin/java
      -DJava_JAVAC_EXECUTABLE=#{java_home}/bin/javac
      -DJava_JAR_EXECUTABLE=#{java_home}/bin/jar
    ]

    system "cmake", "-S", ".", "-B", "build", *args, *std_cmake_args
    system "cmake", "--build", "build"
    system "cmake", "--install", "build"

    pkgshare.install "LICENSE", "COPYING.md", "LICENSES"
  end

  def caveats
    <<~EOS
      Prisma Launcher Linux builds (arm64 and amd64) are currently untested.
      Please report any Linux runtime or packaging issues on GitHub.
    EOS
  end

  test do
    assert_path_exists bin/"prismalauncher"
    assert_predicate bin/"prismalauncher", :executable?
    assert_path_exists pkgshare/"LICENSE"
  end
end
