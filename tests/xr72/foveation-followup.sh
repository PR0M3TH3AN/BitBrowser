#!/bin/sh
# Exercise the patched Blink branch and real GPU probe without an Android build.
set -eu
here=$(CDPATH='' cd -- "$(dirname "$0")" && pwd)
src=$(realpath "${WVRROOT:?set WVRROOT to the patched Chromium source root, before optional trials}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
file=third_party/blink/renderer/platform/graphics/gpu/xr_webgl_drawing_buffer
mkdir -p "$(dirname "$file")"
cp "$src/$file.cc" "$src/$file.h" "$(dirname "$file")/"
git apply "$here/foveation-followup.patch"
python3 - "$file" <<'PY'
from pathlib import Path
import sys
s=Path(sys.argv[1]+'.cc').read_text()
assert 'BASE_FEATURE(kBitBrowserFoveationFollowup, base::FEATURE_DISABLED_BY_DEFAULT)' in s
assert 'int foveation_followup_level_ = 0;' in Path(sys.argv[1]+'.h').read_text()
first=s.index('  auto log_attachment =')
last=s.index('  if (!framebuffer_complete_checked_for_sharedbuffer_',first)
Path('probe.h').write_text(s[first:last])
resize=s.index('  foveation_probe_ = {};',s.index('void XRWebGLDrawingBuffer::Resize('))
Path('resize.h').write_text(s[resize:s.index('  // Free all mailboxes',resize)])
PY
cat >test.cpp <<'CPP'
#include <cassert>
#include <sstream>
#include <string>
#include "gpu/command_buffer/common/bitbrowser_foveation.h"

using GLint=int;
using GLenum=unsigned;
enum {GL_FRAMEBUFFER=1, GL_TEXTURE_2D, GL_NO_ERROR=0, GL_FRAMEBUFFER_COMPLETE=36053};
constexpr bool kBitBrowserFoveationFollowup=true;
bool enabled=false;
namespace base {
struct FeatureList { static bool IsEnabled(bool feature){return feature&&enabled;} };
}
struct DrawingBuffer {
 struct Client {
   int binds=0,restored=0,status_reads=0,reads=0;
   bool lost=false;
   GLenum status=GL_FRAMEBUFFER_COMPLETE;
   GLint answer=1;
   void DrawingBufferClientRestoreTexture2DBinding(){++restored;}
   void BindTexture(int target,int id){assert(target==GL_TEXTURE_2D&&id==71);++binds;}
   void GetTexParameteriv(int target,int name,int* value){
     assert(target==GL_TEXTURE_2D&&name==GL_TEXTURE_FIXED_FOVEATION_BITBROWSER);
     ++reads; *value=answer;
   }
   GLenum CheckFramebufferStatus(int target){assert(target==GL_FRAMEBUFFER);++status_reads;return status;}
   int GetGraphicsResetStatusKHR(){return lost?1:GL_NO_ERROR;}
 } gl;
 bool attached=true;
 Client* client(){return attached?&gl:nullptr;}
 int texture_id(){return 71;}
 const char* ToString(){return "2520x1320";}
} ;
struct Buffer {
 DrawingBuffer state;
 DrawingBuffer* drawing_buffer_=&state;
 DrawingBuffer* shared_buffer_scoped_access_=&state;
 DrawingBuffer& size_=state;
 bool depth_=true,stencil_=false;
 int sample_count()const{return 4;}
 gpu::BitBrowserFoveationProbe foveation_probe_;
 int foveation_followup_level_=0;
 using Answers=decltype(gpu::BitBrowserUnknownFoveationAnswers());
 Answers foveation_held_=gpu::BitBrowserUnknownFoveationAnswers(),foveation_notes_=foveation_held_;
 void resize(){
#include "resize.h"
 }
 std::ostringstream message;
 void frame(int asked,bool matching=true){
   auto* gl=&state.gl;
   int level=matching&&!foveation_probe_.Refused(asked)?asked:0;
#define LOG(...) message
#include "probe.h"
#undef LOG
   if (state.attached)assert(gl->binds==gl->reads&&gl->restored==gl->reads);
 }
};
int main(){
 constexpr int incomplete=36054;
 Buffer normal;
 normal.state.gl.status=incomplete;normal.frame(3);normal.frame(3);
 assert(normal.state.gl.reads==0&&normal.state.gl.status_reads==1);
 enabled=true;
 Buffer healthy;
 healthy.frame(3);healthy.frame(3);
 assert(healthy.state.gl.reads==1&&healthy.foveation_held_[3]==3&&healthy.state.gl.status_reads==1);
 Buffer b;
 auto& gl=b.state.gl;
 gl.status=incomplete;b.frame(3,false);
 assert(!gl.status_reads&&!gl.reads);
 b.frame(3);
 assert(gl.reads==1&&b.foveation_followup_level_==3);
 assert(b.message.str().find("enabled 1, notes 0")!=std::string::npos);
 b.frame(3,false);
 assert(gl.status_reads==1&&b.foveation_followup_level_==3);
 gl.status=GL_FRAMEBUFFER_COMPLETE;gl.answer=gpu::BitBrowserFoveationAnswer(false,gpu::kBitBrowserFoveationNotSent);
 for(int i=0;i<60;++i)b.frame(3);
 assert(gl.status_reads==2&&gl.reads==2);
 assert(b.message.str().find("effective 0, status 36053")!=std::string::npos);
 assert(b.message.str().find("enabled 0, notes 32768")!=std::string::npos);
 assert(b.foveation_held_[3]==-1&&b.foveation_notes_[3]==-1);
 b.resize();gl.status=incomplete;b.frame(3);b.resize();b.frame(0);
 assert(gl.status_reads==3&&!b.foveation_followup_level_);
 Buffer priv;
 priv.state.gl.status=incomplete;priv.frame(7);priv.state.gl.status=GL_FRAMEBUFFER_COMPLETE;priv.frame(3);priv.frame(0);
 assert(priv.state.gl.status_reads==2&&!priv.foveation_followup_level_&&priv.foveation_held_[3]==3);
 for(bool lost:{true,false}){
   Buffer reset;reset.state.gl.lost=lost;reset.state.gl.status=lost?incomplete:0;reset.frame(3);
   assert(!reset.foveation_followup_level_&&!reset.state.gl.reads);
   Buffer fallback;fallback.state.gl.status=incomplete;fallback.frame(3);
   fallback.state.gl.lost=lost;fallback.state.gl.status=lost?incomplete:0;fallback.frame(3);
   assert(!fallback.foveation_followup_level_&&fallback.state.gl.reads==1);
   assert(fallback.message.str().find("enabled -1, notes -1")!=std::string::npos);
 }
}
CPP
c++ -std=c++20 -Wall -Wextra -Werror -I"$src" test.cpp -o test
./test
echo "ok   failed image and fallback diagnostics, one matching follow-up only"
