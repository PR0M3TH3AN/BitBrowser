"""Test the actual C++ eye crop math included in the two distribution patches."""
import pathlib
import subprocess
import tempfile

patches = pathlib.Path(__file__).resolve().parents[2] / 'patches'


def extract(pattern, first, last):
    path, = patches.glob(pattern)
    added = '\n'.join(line[1:] for line in path.read_text().splitlines() if line.startswith('+'))
    return added[added.index(first):added.index(last, added.index(first))]


usable = extract('chromium/0023-*', 'const auto usable', 'if (usable(')
coords = extract('wolvic/0036-*', 'const auto setUV', 'setUV(aLeftEye')
test = '''
#include <cassert>
#include <cmath>
using GLfloat = float;
namespace device {
struct EyeRect { float mX,mY,mWidth,mHeight; };
}
namespace gfx {
struct RectF {
  float a,b,w,h;
  float x() const{return a;}
  float y() const{return b;}
  float width() const{return w;}
  float height() const{return h;}
  float right() const{return a+w;}
  float bottom() const{return b+h;}
};
}
int main(){
''' + usable + coords + '''
  float uv[8]{};
  for(float base:{0.f, .5f}){
    for(float scale:{1.f, .75f, .50f, 1.f}){
      gfx::RectF r{base,1-scale,scale/2,scale};
      assert(usable(r));
      setUV({r.x(),r.y(),r.width(),r.height()},base,uv);
      assert(uv[0]==base && uv[1]==1-scale && uv[2]==base && uv[3]==1);
      assert(uv[4]==base+scale/2 && uv[5]==1-scale && uv[6]==base+scale/2 && uv[7]==1);
    }
    for(float w:{0.f, -1.f, 1.2f, INFINITY, NAN}){
      assert(!usable({base,0,w,1}));
      setUV({base,0,w,1},base,uv);
      assert(uv[0]==base && uv[1]==0 && uv[6]==base+.5f && uv[7]==1);
    }
  }
}
'''
with tempfile.TemporaryDirectory() as tmp:
    exe = pathlib.Path(tmp) / 'check'
    subprocess.run(['c++', '-std=c++17', '-include', 'initializer_list', '-x', 'c++',
                    '-', '-o', str(exe)], input=test, text=True, check=True)
    subprocess.run([str(exe)], check=True)
print('PASS eye bounds, UV orientation, invalid fallback and reset')
