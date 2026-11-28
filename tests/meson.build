if get_option('tests')
  doctestDep = dependency('doctest', version: '>=2.4.12', method: 'pkg-config', include_type: 'system')

  unitTests = executable('cxxformatTests',
    files(
      'unit/testMain.cpp',
      'unit/testOptions.cpp',
      'unit/testCli.cpp',
      'unit/testConfig.cpp',
      'unit/testFormatter.cpp',
      'unit/testDiff.cpp',
      'unit/testFilesystem.cpp',
      '../src/cli.cpp',
    ),
    dependencies: [cxxfmtDep, doctestDep, clippDep],
  )

  test('unit', unitTests, timeout: 120)

  python = import('python').find_installation('python3')
  test('fixtures',
    python,
    args: [files('runFixtures.py'), cxxfmt, meson.project_source_root()],
    timeout: 300,
  )
endif
