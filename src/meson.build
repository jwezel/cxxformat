cxxfmtCoreSources = files(
  'app.cpp',
  'context.cpp',
  'config.cpp',
  'diagnostic.cpp',
  'source.cpp',
  'parser.cpp',
  'token.cpp',
  'formatter.cpp',
  'diff.cpp',
  'filesystem.cpp',
  'options.cpp',
)

cxxfmtCore = static_library('cxxformatCore',
  cxxfmtCoreSources,
  include_directories: inc,
  dependencies: [glazeDep, tsDep, tsCppDep, threadsDep],
)

cxxfmtDep = declare_dependency(
  link_with: cxxfmtCore,
  include_directories: inc,
  dependencies: [glazeDep, tsDep, tsCppDep, threadsDep],
)

clippDep = dependency('clipp', version: '>=1.2.3', method: 'pkg-config', include_type: 'system')

cxxfmt = executable('c++format',
  files('main.cpp', 'cli.cpp'),
  dependencies: [cxxfmtDep, clippDep],
  install: true,
)
