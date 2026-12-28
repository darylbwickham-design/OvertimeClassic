// Shared by the runtime and the offline meter. Samples are mono PCM16 at 24 kHz.
namespace HWVoiceMix
{
 inline float Slider(float V){return V>0.f?(V<1.f?V:1.f):0.f;}
 // +6 dB on the component, after Render. Preserve slider scaling and mute.
 constexpr float PlaybackGain=1.995262315f;
 inline float Volume(float Master,float Dialogue){return Slider(Master)*Slider(Dialogue)*PlaybackGain;}

 // Estimate intersample peaks at quarter-sample positions with a
 // normalized 12-tap Lanczos kernel. This affects gain, never pitch.
 inline float PeakAt(const int16* X)
 {
  constexpr float Quarter[]={-.005966088f,.018873715f,-.040333922f,.078418569f,-.167415517f,.897400396f,
    .292338315f,-.111316403f,.056334155f,-.028230685f,.011593872f,-.001696409f};
  constexpr float Half[]={-.005197637f,.021212659f,-.047900806f,.093885580f,-.190913930f,.628914135f};
  float A=0,B=0,C=0;
  for(int32 J=0;J<6;++J){
   const float L=X[J-5],R=X[6-J];
   A+=L*Quarter[J]+R*Quarter[11-J];
   B+=(L+R)*Half[J];
   C+=R*Quarter[J]+L*Quarter[11-J];
  }
  float Best=0;
  for(float V:{A,B,C}){if(V<0)V=-V;if(V>Best)Best=V;}
  return Best;
 }
 // Interpolate the more restrictive gains of adjacent 1 ms blocks.
 // Always measure the next block before overwriting its neighbours.
 inline void Render(int16* Samples,int32 Count,float Gain,int32 Ceiling)
 {
  constexpr int32 Block=24;
  auto Allowed=[&](int32 Begin){
   float Peak=0;
   for(int32 I=Begin;I<Count&&I<Begin+Block;++I){
    const int32 A=Samples[I]<0?-int32(Samples[I]):int32(Samples[I]);
    if(A>Peak)Peak=A;
    if(I>=5&&I+6<Count){
     const float Between=PeakAt(Samples+I);
     if(Between>Peak)Peak=Between;
    }
   }
   return Peak*Gain>Ceiling?float(Ceiling)/Peak:Gain;
  };
  float Current=Allowed(0),Left=Current;
  for(int32 Begin=0;Begin<Count;Begin+=Block){
   const float Next=Allowed(Begin+Block);
   float Right=Next<Current?Next:Current;
   // Allow a gradual recovery after a loud transient.
   if(Right>Left+Gain*.12f)Right=Left+Gain*.12f;
   const float Step=(Right-Left)/Block;
   for(int32 I=Begin;I<Count&&I<Begin+Block;++I)
    Samples[I]=int16(Samples[I]*(Left+Step*(I-Begin)));
   Left=Right;Current=Next;
  }
 }
}
