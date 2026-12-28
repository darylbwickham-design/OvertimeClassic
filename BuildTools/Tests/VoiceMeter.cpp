// Stream raw little-endian, mono PCM16 test cases through the in-game mixer.
#include <cstdio>
#include <cstdint>
#include <vector>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
using int16=int16_t;
using int32=int32_t;
#include "../../Source/Highwater/Private/VoiceMix.inl"
int main(){
#ifdef _WIN32
 _setmode(_fileno(stdin),_O_BINARY);
 _setmode(_fileno(stdout),_O_BINARY);
#endif
 int32 Count,Ceiling;
 float Gain;
 while(std::fread(&Count,4,1,stdin)==1){
  if(Count<=0||Count>524288||std::fread(&Gain,4,1,stdin)!=1||std::fread(&Ceiling,4,1,stdin)!=1||
     !(Gain>0&&Gain<16)||Ceiling<1||Ceiling>32000)return 1;
  std::vector<int16> Samples(Count);
  if(std::fread(Samples.data(),2,Count,stdin)!=size_t(Count))return 2;
  HWVoiceMix::Render(Samples.data(),Count,Gain,Ceiling);
  if(std::fwrite(Samples.data(),2,Count,stdout)!=size_t(Count)||std::fflush(stdout))return 3;
 }
 return std::ferror(stdin)?4:0;
}
