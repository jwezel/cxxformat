from conan import ConanFile
from conan.tools.files import copy
from conan.tools.gnu import PkgConfigDeps
from conan.tools.layout import basic_layout
from conan.tools.meson import Meson, MesonToolchain
import os


class CxxFormatConan(ConanFile):
    name = "cxxformat"
    version = "0.2.0"
    license = "GPL-2.0-only"
    url = "https://github.com/jwezel/cxxformat"
    homepage = "https://github.com/jwezel/cxxformat"
    description = "Structured-indentation formatter for C++ source code"
    topics = ("formatter", "cpp", "structured-indentation", "clang-format")
    package_type = "application"
    settings = "os", "arch", "compiler", "build_type"

    requires = (
        "clipp/1.2.3",
        "glaze/9.1.0",
        "tree-sitter-cpp/0.23.4",
    )

    exports_sources = (
        "meson.build",
        "meson.options",
        "src/*",
        "include/*",
        "tests/*",
        "docs/*",
        "README.md",
        "CONTRIBUTING.md",
        "DESIGN.md",
        "ROADMAP.md",
        "MEMORY.md",
        "LICENSE",
    )

    def layout(self):
        basic_layout(self)

    def requirements(self):
        self.test_requires("doctest/2.4.12")

    def generate(self):
        tc = MesonToolchain(self)
        tc.generate()
        deps = PkgConfigDeps(self)
        deps.generate()

    def build(self):
        meson = Meson(self)
        meson.configure()
        meson.build()

    def package(self):
        meson = Meson(self)
        meson.install()
        copy(self, "LICENSE", src=self.source_folder,
             dst=os.path.join(self.package_folder, "licenses"))

    def package_info(self):
        self.cpp_info.bindirs = ["bin"]
        self.cpp_info.libdirs = []
