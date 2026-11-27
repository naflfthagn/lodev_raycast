import io

path = 'src/main.cpp'
src = io.open(path, encoding='utf-8').read()

start = src.index('struct SceneConfig {')
end = src.index('rc::Camera cameraAt(double t)')
src = src[:start] + src[end:]

src = src.replace('#include "textures.hpp"',
                  '#include "scene_io.hpp"\n#include "textures.hpp"', 1)
src = src.replace('    SceneConfig cfg;', '    rc::SceneConfig cfg;')
src = src.replace('if (!loadScene(scenePath, scene, cfg, err))',
                  'if (!rc::loadScene(scenePath, scene, cfg, err))')

io.open(path, 'w', encoding='utf-8', newline='\n').write(src)
print('patched', path)
