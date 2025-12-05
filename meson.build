project(
  'siroware',
  'cpp',
  version: '1.0',
  default_options: [
    'cpp_std=c++17',
  ],
)

# GLFW setup - разные имена для разных систем
if host_machine.system() == 'windows'
  glfw_dep = dependency('glfw3', required: false)
  
  if not glfw_dep.found()
    # Для Windows часто нужно искать библиотеку вручную
    glfw_lib = meson.get_compiler('cpp').find_library('glfw3', required: false)
    
    if not glfw_lib.found()
      glfw_lib = meson.get_compiler('cpp').find_library('glfw3dll', required: false)
    endif
    
    if not glfw_lib.found()
      # Последний вариант - ручное указание
      glfw_dep = declare_dependency(
        link_args: ['-lglfw3', '-lopengl32', '-lgdi32']
      )
    else
      glfw_dep = glfw_lib
    endif
  endif
  
  # Для Windows нужны дополнительные библиотеки
  win_deps = [
    dependency('opengl32', required: true),
    meson.get_compiler('cpp').find_library('gdi32', required: true),
    meson.get_compiler('cpp').find_library('user32', required: true),
  ]
  
  dependencies = [glfw_dep] + win_deps
  
else
  # Для Linux/macOS
  glfw_dep = dependency('glfw3', required: false)
  
  if not glfw_dep.found()
    glfw_dep = dependency('glfw', required: false)
    
    if not glfw_dep.found()
      glfw_dep = meson.get_compiler('cpp').find_library('glfw3', required: true)
    endif
  endif
  
  opengl_dep = dependency('gl', required: false)
  if not opengl_dep.found()
    opengl_dep = meson.get_compiler('cpp').find_library('GL', required: true)
  endif
  
  dependencies = [glfw_dep, opengl_dep]
endif

# Get current source directory
project_source_dir = meson.current_source_dir()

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
)

executable(
  'siroware',
  src,
  include_directories: [
    include_directories('include'),
    neurosdk2_inc_dir,  # <-- This allows #include <neurosdk_headers.h>
  ],
  dependencies: dependencies,
)