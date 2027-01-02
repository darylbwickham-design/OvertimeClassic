// Included inside Cryo. Only our own vertex buffers and surface maps are on disk.
// The actual chair, pod and armature assets remain in the running game's packages.
struct Fabric {
 TArray<FVector> Points,Normals;
 TArray<FVector2D> UV;
 TArray<FProcMeshTangent> Tangents;
 TArray<int32> Indices;
 void Spawn(UProceduralMeshComponent* M)const{
  M->CreateMeshSection(0,Points,Indices,Normals,UV,TArray<FColor>(),Tangents,false);
 }
};
struct Reader {
 TArray<uint8> Bytes;int32 Off=4;
 bool Load(const FString& File,const ANSICHAR* Token){
  Off=4;
  return FFileHelper::LoadFileToArray(Bytes,*File)&&Bytes.Num()>4&&FMemory::Memcmp(Bytes.GetData(),Token,4)==0;
 }
 bool Read(void* D,int32 Count){
  if(Count<0||Count>Bytes.Num()-Off)return false;
  FMemory::Memcpy(D,Bytes.GetData()+Off,Count);Off+=Count;return true;
 }
};
static constexpr int32 AssemblyCount=10;
static Fabric Lock[AssemblyCount];
static TArray<uint8> Maps;
static TArray<TStrongObjectPtr<UTexture2D>> Skins;
static bool Loaded=false;
static FTSTicker::FDelegateHandle WarmId;
static bool Prepare(){
 const auto Plugin=IPluginManager::Get().FindPlugin(TEXT("Highwater"));
 if(!Plugin.IsValid())return false;
 FString Base=Plugin->GetBaseDir()/TEXT("Resources/Transfer");
 Reader R;
 if(!R.Load(Base/TEXT("Airlock.bin"),"LF04"))return false;
 for(auto& A:Lock){
  int32 Nv=0,Ni=0;
  if(!R.Read(&Nv,4)||!R.Read(&Ni,4)||Nv<=0||Nv>120000||Ni<3||Ni>240000||Ni%3)return false;
  A.Points.Reserve(Nv);A.Normals.Reserve(Nv);A.UV.Reserve(Nv);
  A.Tangents.SetNum(Nv);A.Indices.SetNumUninitialized(Ni);
  for(int32 I=0;I<Nv;++I){
   float V[8];if(!R.Read(V,sizeof(V)))return false;
   for(float X:V)if(!FMath::IsFinite(X)||FMath::Abs(X)>3000)return false;
   A.Points.Emplace(V[0],V[1],V[2]);A.Normals.Emplace(V[3],V[4],V[5]);A.UV.Emplace(V[6],V[7]);
  }
  if(!R.Read(A.Indices.GetData(),Ni*4))return false;
  for(int32 I:A.Indices)if(I<0||I>=Nv)return false;
  for(int32 J=0;J<Ni;J+=3){
   int32 I=A.Indices[J],B=A.Indices[J+1],C=A.Indices[J+2];
   FVector E=A.Points[B]-A.Points[I],F=A.Points[C]-A.Points[I];
   FVector2D U=A.UV[B]-A.UV[I],V=A.UV[C]-A.UV[I];
   double Sign=(U.X*V.Y-U.Y*V.X)<0?-1.:1.;
   FVector T=(E*V.Y-F*U.Y)*Sign;
   for(int32 K:{I,B,C}){
    auto N=A.Normals[K];
    A.Tangents[K]=FProcMeshTangent((T-N*(N|T)).GetSafeNormal(),Sign>0);
   }
  }
 }
 if(R.Off!=R.Bytes.Num()||!R.Load(Base/TEXT("Finishes.bin"),"LF14"))return false;
 Maps=MoveTemp(R.Bytes);return true;
}
// Allocate outside the cinematic on a game-thread ticker after engine startup.
static bool Warm(){
 if(Skins.Num()==10)return true;
 if(!Loaded||Maps.Num()==0)return false;
 Reader R;R.Bytes=MoveTemp(Maps);
 Skins.Reset();
 for(int32 J=0;J<10;++J){
  int32 X=0,Y=0;
  if(!R.Read(&X,4)||!R.Read(&Y,4)||X!=(J<3?1024:J<9?960:512)||Y!=(J<3?1024:J<9?540:128))return false;
  int32 Len=X*Y*4;
  if(R.Bytes.Num()-R.Off<Len)return false;
  auto* T=UTexture2D::CreateTransient(X,Y,PF_B8G8R8A8,NAME_None,TConstArrayView64<uint8>(R.Bytes.GetData()+R.Off,Len));
  if(!T)return false;
  Skins.Emplace(T);
  if(J==1||J==2){T->SRGB=false;T->UpdateResource();}
  R.Off+=Len;
 }
 UE_LOG(LogCryoPod,Display,TEXT("Transfer resources ready: ten assemblies, three PBR maps, six frost layers, one eyelid mask"));
 return true;
}
static bool Preflight(float){
 WarmId.Reset();if(!Warm())UE_LOG(LogCryoPod,Error,TEXT("Transfer texture preflight failed. Native visuals retained."));return false;
}
class SThaw final:public SLeafWidget{
 FSlateBrush Brush[8];
public:
 SLATE_BEGIN_ARGS(SThaw){} SLATE_END_ARGS()
 void Construct(const FArguments&){
  SetVisibility(EVisibility::HitTestInvisible);
  for(int32 I=0;I<8;++I){
   Brush[I].DrawAs=ESlateBrushDrawType::Image;Brush[I].SetResourceObject(Skins[FMath::Min(I+3,9)].Get());
  }
  Brush[7].Mirroring=ESlateBrushMirrorType::Vertical;
 }
 double Seconds=0;
 FVector2D ComputeDesiredSize(float)const override{return FVector2D(1,1);}
 int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& L,int32 Layer,const FWidgetStyle&,bool)const override{
  if(Seconds>=6.6)return Layer;
  const FVector2D Size=G.GetLocalSize();
  auto Pane=[&](int32 I,float Y,float Height,float A){
   if(A<=0||Height<=0)return;
   FSlateDrawElement::MakeBox(L,++Layer,G.ToPaintGeometry(FVector2f(Size.X,Height*Size.Y),FSlateLayoutTransform(FVector2f(0,Y*Size.Y))),&Brush[I],ESlateDrawEffect::None,FLinearColor(1,1,1,A));
  };
  for(int32 I=0;I<6;++I)Pane(I,0,1,1-Ease(Seconds,.52+I*.60,2.36+I*.59));
  float H=.69f*(1-Ease(Seconds,.13,1.66))+.075f*Ease(Seconds,1.05,1.23)*(1-Ease(Seconds,1.23,1.57));
  Pane(6,0,H,1);Pane(7,1-H,H,1);return Layer;
 }
};
// A travelling, ribbed hose and ferrule, with geometry updated in place.
struct Feed {
 Fabric F;
 TWeakObjectPtr<UProceduralMeshComponent> Part;
 void Shape(FVector Start,FVector Tip,float Retraction){
  const int32 Bands=39,Radial=12;
  bool First=F.Indices.IsEmpty();
  F.Points.Reset();F.Normals.Reset();F.Tangents.Reset();F.UV.Reset();
  auto Path=[&](double U){
   double V=Retraction+(1-Retraction)*U;
   return Start+(Tip-Start)*V+FVector(0,5.2,-7.5)*FMath::Sin(V*PI);
  };
  // Share positions at the ferrule seams but split their UVs. Interpolating
  // between distant atlas swatches would paint stripes across the rubber.
  for(int32 Strip=0;Strip<3;++Strip){
   int32 StartRing=Strip==0?0:Strip==1?2:5;
   int32 LastRing=Strip==0?2:Strip==1?5:Bands;
   int32 Tile=Strip==0?4:Strip==1?3:2;
   for(int32 J=StartRing;J<=LastRing;++J){
   double U=double(J)/Bands;
   FVector P=Path(U),D=(Path(U+.002)-Path(U-.002)).GetSafeNormal();
   FVector X=(D^FVector::UpVector).GetSafeNormal(),Y=D^X;
   double Radius=(J==0?1.55:J<4?1.84:J<6?1.5:J%2?.96:1.12)*(1-Ease(Retraction,.90,1.));
   for(int32 I=0;I<=Radial;++I){
    double Ang=2*PI*I/Radial;
    FVector N=X*FMath::Cos(Ang)+Y*FMath::Sin(Ang);
    F.Points.Add(P+N*Radius);F.Normals.Add(N);
    F.Tangents.Emplace(D^N,false);
    F.UV.Emplace((Tile%4+.05+.9*I/Radial)/4,(Tile/4+.08+.84*(J-StartRing)/(LastRing-StartRing))/4);
    if(First&&J>StartRing&&I){
     int32 B=F.Points.Num()-1,A=B-Radial-1;
     F.Indices.Append({A-1,B,A,A-1,B-1,B});
    }
   }
   }
  }
  if(auto* M=Part.Get()){
   if(First)F.Spawn(M);else M->UpdateMeshSection(0,F.Points,F.Normals,F.UV,TArray<FColor>(),F.Tangents);
  }
 }
};
