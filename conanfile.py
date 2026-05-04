from conan import ConanFile

class Application(ConanFile):
    settings = "os", "compiler", "arch", "build_type"
    generators = "PkgConfigDeps"

    requires = (
        "piper/2023.11.14-2@aurora",
        "espeak-ng-data/1.52.0-rhasspy@aurora",
    )
