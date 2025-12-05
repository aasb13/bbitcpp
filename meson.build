project(
  'siroware',
  'cpp',
  version: '1.0',
  default_options: [
    'cpp_std=c++17',
  ],
)

# Поиск GLFW - разные имена для разных систем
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

src = files(
  'src/main.cpp',
)

executable(
  'siroware',
  src,
  include_directories: include_directories('include'),
  dependencies: dependencies,
)
