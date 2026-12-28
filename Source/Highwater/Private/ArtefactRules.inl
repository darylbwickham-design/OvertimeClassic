namespace HWArtefact
{
 // Cue 09 requires a verified first photograph received by Survey Control.
 // Classic has no such state. Never infer it from milestones or save new data.
 inline void Refill(TArray<int32>& Bag,bool Rare)
 {
  if(Rare){for(int32 Id:{5,6,7,8,10})Bag.Add(Id);}
  else{for(int32 Id:{1,2,3,4})Bag.Add(Id);}
 }
 inline int32 Select(const TArray<int32>& Bag,int32 Last,int32 Index)
 {
  return Bag[Index]==Last&&Bag.Num()>1?(Index+1)%Bag.Num():Index;
 }
 inline bool Caption(double Time,float Start,float End){return Time>=Start&&Time<End;}
 inline bool LeftRange(float Distance,float NativeRange)
 {
  // The pickup can remain significant long after the listener has left.
  // Bound only an already playing 2D voice, never the game's selection.
  return Distance>2500.f||(NativeRange>0.f&&Distance>NativeRange);
 }
 template<class T>
 bool VoiceReady(T* Voice,T* Loop,const void* World)
 {
  return IsValid(Voice)&&Voice!=Loop&&Voice->GetWorld()==World&&Voice->IsRegistered()&&Voice->HasActiveEvents();
 }
}
