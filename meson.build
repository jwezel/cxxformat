project('cxxformat', 'cpp',
  version: '0.1.0',
  license: 'GPL-2.0-only',
  meson_version: '>=1.2.0',
  default_options: [
    'cpp_std=c++23',
    'warning_level=3',
    'buildtype=debugoptimized',
    'b_ndebug=if-release',
  ])

cpp = meson.get_compiler('cpp')

if cpp.get_id() == 'msvc'
  add_project_arguments('/Zc:preprocessor', language: 'cpp')
endif

add_project_arguments(
  cpp.get_supported_arguments([
    '-Wconversion',
    '-Wpedantic',
    '-Wnon-virtual-dtor',
    '-Wno-missing-field-initializers',
  ]),
  language: 'cpp')

glazeDep = dependency('glaze', version: '>=9.1.0', method: 'pkg-config', include_type: 'system')
tsDep = dependency('tree-sitter', version: '>=0.24.3', method: 'pkg-config', include_type: 'system')
tsCppDep = dependency('tree-sitter-cpp', version: '>=0.23.4', method: 'pkg-config', include_type: 'system')
threadsDep = dependency('threads')

inc = include_directories('include')

subdir('src')
subdir('tests')
