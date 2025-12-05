project(
  'siroware',
  'cpp',
  version: '1.0',
  default_options: [
    'cpp_std=c++17',
  ],
)

# Get current source directory
project_source_dir = meson.current_source_dir()

# GLFW setup - use local libraries from ./lib/glfw
if host_machine.system() == 'windows'
  # Windows GLFW setup
  glfw_inc_dir = include_directories('lib/glfw/glfw-3.4/include')
  
  # Find appropriate GLFW library for Windows
  glfw_lib_path = project_source_dir / 'lib/glfw/glfw-3.4.bin.WIN64'
  
  # Try to find the library in vc2022 directory first, then others
  vc2022_path = glfw_lib_path / 'lib-vc2022'
  vc2019_path = glfw_lib_path / 'lib-vc2019'
  vc2017_path = glfw_lib_path / 'lib-vc2017'
  
  # Try to find glfw3 library
  glfw_lib = meson.get_compiler('cpp').find_library(
    'glfw3',
    dirs: [vc2022_path, vc2019_path, vc2017_path],
    required: false
  )
  
  # If glfw3 not found, try glfw3dll
  if not glfw_lib.found()
    glfw_lib = meson.get_compiler('cpp').find_library(
      'glfw3dll',
      dirs: [vc2022_path, vc2019_path, vc2017_path],
      required: false
    )
  endif
  
  # If still not found, fall back to system
  if not glfw_lib.found()
    glfw_lib = meson.get_compiler('cpp').find_library('glfw3', required: true)
  endif
  
  # Windows-specific dependencies
  win_deps = [
    dependency('opengl32', required: true),
    meson.get_compiler('cpp').find_library('gdi32', required: true),
    meson.get_compiler('cpp').find_library('user32', required: true),
    meson.get_compiler('cpp').find_library('shell32', required: true),
  ]
  
  dependencies = [glfw_lib] + win_deps
  
else
  # Linux GLFW setup
  glfw_inc_dir = include_directories('lib/glfw/glfw-3.4/include')
  
  # Build GLFW from source for Linux
  glfw_src_dir = project_source_dir / 'lib/glfw/glfw-3.4'
  
  # Check if GLFW is already built, if not, we need to build it
  # For now, we'll try to use the system library as fallback
  # In a real scenario, you might want to build GLFW as a subproject
  
  # Try to find GLFW library locally first (if you have pre-built binaries)
  glfw_lib_path = project_source_dir / 'lib/glfw'
  
  # Look for pre-built Linux GLFW library
  glfw_lib = meson.get_compiler('cpp').find_library(
    'glfw',
    dirs: glfw_lib_path,
    required: false
  )
  
  # If local GLFW not found, build it from source
  if not glfw_lib.found()
    # Note: In a real project, you might want to use GLFW as a subproject
    # For now, fall back to system library
    glfw_dep = dependency('glfw3', required: false)
    if not glfw_dep.found()
      glfw_dep = dependency('glfw', required: true)
    endif
    glfw_lib = glfw_dep
  endif
  
  # Linux OpenGL dependency
  opengl_dep = dependency('gl', required: false)
  if not opengl_dep.found()
    opengl_dep = meson.get_compiler('cpp').find_library('GL', required: true)
  endif
  
  # X11 dependencies for Linux
  x11_deps = [
    dependency('x11', required: true),
    dependency('xrandr', required: true),
    dependency('xinerama', required: true),
    dependency('xcursor', required: true),
    dependency('xi', required: true),
  ]
  
  dependencies = [glfw_lib, opengl_dep] + x11_deps
endif

# Neurosdk2 setup
if host_machine.system() == 'windows'
  # Windows headers
  neurosdk2_inc_dir = include_directories('lib/neurosdk2/windows/include')
  
  # Windows library (64-bit or 32-bit)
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
  
else
  # Linux headers
  neurosdk2_inc_dir = include_directories('lib/neurosdk2/linux/include')
  
  # Linux library - use absolute path
  neurosdk2_lib_path = project_source_dir / 'lib/neurosdk2/linux/x64'
  neurosdk2_lib = meson.get_compiler('cpp').find_library(
    'neurosdk2',
    dirs: neurosdk2_lib_path,
    required: true
  )
endif

# Add neurosdk2 to dependencies list
dependencies += [neurosdk2_lib]

src = files(
  'src/main.cpp',
  'src/fontutil.cpp',
)

executable(
  'siroware',
  src,
  include_directories: [
    include_directories('include'),
    glfw_inc_dir,
    neurosdk2_inc_dir,
  ],
  dependencies: dependencies,
  install: false,
)