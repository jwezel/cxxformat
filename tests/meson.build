if get_option('tests')
  doctestDep = dependency('doctest', version: '>=2.4.12', method: 'pkg-config', include_type: 'system')

  unitTests = executable('cxxformatTests',
    files(
      'unit/test_main.cpp',
      'unit/test_options.cpp',
      'unit/test_cli.cpp',
      'unit/test_config.cpp',
      'unit/test_formatter.cpp',
      'unit/test_diff.cpp',
      'unit/test_filesystem.cpp',
      '../src/cli.cpp',
    ),
    dependencies: [cxxfmtDep, doctestDep, clippDep],
  )

  test('unit', unitTests, timeout: 120)

  python = import('python').find_installation('python3')
  test('fixtures',
    python,
    args: [files('run_fixtures.py'), cxxfmt, meson.project_source_root()],
    timeout: 300,
  )
endif
