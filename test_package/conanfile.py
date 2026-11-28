from conan import ConanFile
import os


class CxxFormatTestPackage(ConanFile):
    settings = "os", "arch", "compiler", "build_type"

    def requirements(self):
        self.requires(self.tested_reference_str)

    def test(self):
        binary = os.path.join(
            self.dependencies["cxxformat"].package_folder, "bin", "c++format"
        )
        self.run(f'"{binary}" --version')
