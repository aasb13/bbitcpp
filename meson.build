project(
  'siroware',
  'cpp',
  version: '1.0',
  default_options: [
    'cpp_std=c++17',
  ],
)

project_source_dir = meson.current_source_dir()


# --------------------------------------------------
# Neurosdk2 setup
# --------------------------------------------------
if host_machine.system() == 'windows'

  neurosdk2_inc_dir = include_directories('lib/neurosdk2/windows/include')

  if host_machine.cpu_family() == 'x86_64'
    neurosdk2_lib_path = project_source_dir / 'lib/neurosdk2/windows/x64'
    neurosdk2_lib = meson.get_compiler('cpp').find_library(
      'neurosdk2-x64',
      dirs: neurosdk2_lib_path,
      required: true
    )
  else
    neurosdk2_lib_path = project_source_dir / 'lib/neurosdk2/windows/x86'
    neurosdk2_lib = meson.get_compiler('cpp').find_library(
      'neurosdk2-x32',
      dirs: neurosdk2_lib_path,
      required: true
    )
  endif

else # Linux

  neurosdk2_inc_dir = include_directories('lib/neurosdk2/linux/include')
  neurosdk2_lib_path = project_source_dir / 'lib/neurosdk2/linux/x64'
  neurosdk2_lib = meson.get_compiler('cpp').find_library(
    'neurosdk2',
    dirs: neurosdk2_lib_path,
    required: true
  )
endif


# --------------------------------------------------
# EmotionsStateArtifacts library (libem_st_artifacts)
# --------------------------------------------------
if host_machine.system() == 'windows'

  emotions_inc_dir = include_directories(
	'lib/libemotions/EmotionsStateArtifacts-cpp/include'
  )

  if host_machine.cpu_family() == 'x86_64'
    emotions_lib_path = project_source_dir / 'lib/libemotions/EmotionsStateArtifacts-cpp'
    emotions_lib = meson.get_compiler('cpp').find_library(
      'em_st_artifacts-x64',
      dirs: emotions_lib_path,
      required: true
    )
  else
    emotions_lib_path = project_source_dir / 'lib/libemotions/EmotionsStateArtifacts-cpp'
    emotions_lib = meson.get_compiler('cpp').find_library(
      'em_st_artifacts-x86',
      dirs: emotions_lib_path,
      required: true
    )
  endif

else # Linux

  emotions_inc_dir = include_directories(
    'lib/libemotions/linux_em_st_artifacts/astra/raw'
  )

  emotions_lib_path = project_source_dir / 'lib/libemotions/linux_em_st_artifacts/astra/raw'

  emotions_lib = meson.get_compiler('cpp').find_library(
    'em_st_artifacts',
    dirs: emotions_lib_path,
    required: true
  )
endif


# --------------------------------------------------
# Dependencies
# --------------------------------------------------
dependencies = [
  neurosdk2_lib,
  emotions_lib,
]


# --------------------------------------------------
# Sources
# --------------------------------------------------
src = files(
  'src/main.cpp',
)


# --------------------------------------------------
# Executable
# --------------------------------------------------
executable(
  'siroware',
  src,
  include_directories: [
    include_directories('include'),
    neurosdk2_inc_dir,
    emotions_inc_dir,
  ],
  dependencies: dependencies,
  install: false,
)
