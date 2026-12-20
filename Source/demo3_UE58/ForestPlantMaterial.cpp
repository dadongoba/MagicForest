#include "ForestPlantMaterial.h"
#if WITH_EDITOR
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionConstant3Vector.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionGetMaterialAttributes.h"
#include "Materials/MaterialExpressionSetMaterialAttributes.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureObjectParameter.h"
#include "Materials/MaterialExpressionTime.h"
#include "Materials/MaterialExpressionTransformPosition.h"
#include "Materials/MaterialExpressionVertexInterpolator.h"
#include "Materials/MaterialExpressionWorldPosition.h"
namespace
{
 template<class T> T* PlantNode(UMaterial* Material,int X,int Y)
 {
  auto* Node=CastChecked<T>(UMaterialEditingLibrary::CreateMaterialExpression(Material,T::StaticClass(),X,Y));
  Node->Desc=TEXT("ForestPlant_v3");
  return Node;
 }
 void PlantInput(UMaterialExpressionCustom* Node,FName Name,UMaterialExpression* Source,int Index=0)
 {
  auto& Pin=Node->Inputs.AddDefaulted_GetRef();Pin.InputName=Name;Pin.Input.Connect(Index,Source);
 }
 // Sample the resting instance pivot. The crown, stem and moving leaf tips stay together.
 const TCHAR* PlantUV=TEXT(R"(
 float2 uv=(Pivot.xy-Bounds.xy)/max(1.0, Bounds.z);
 return uv;
 )");
 const TCHAR* PlantMotion=TEXT(R"(
 float2 uv=(Pivot.xy-Bounds.xy)/max(1.0,Bounds.z);
 float inside=step(0.0,min(uv.x,uv.y))*step(max(uv.x,uv.y),1.0);
 float4 s=Texture2DSampleLevel(Plants,PlantsSampler,saturate(uv),0)*inside*Enabled*Active;
 float3 d=Rest-Pivot;
 float h=max(d.z,0.0);
 float weight=smoothstep(0.0,lerp(32.0,380.0,Woody),h);
 float phase=dot(Pivot.xy,float2(.0127,.0073));
 float gust=sin(Seconds*3.2+phase)+.52*sin(Seconds*6.7+phase*.73);
 float2 push=float2(gust,cos(Seconds*4.1-phase));
 float3 wind=Original*(1.0-.60*s.r-.97*s.a+.25*s.b);
 float3 delta=float3(push*s.b*lerp(9.0,15.0,Woody),0.0);
 // No trunk/root scaling. Low plants bend out and down or gain height and spread.
 float bend=.42*s.r+.73*s.a;
 delta.xy+=clamp(d.xy,-50.0,50.0)*(.32*s.g+.35*bend)*(1.0-Woody);
 delta.z+=min(h,95.0)*(.40*s.g-bend)*(1.0-Woody);
 delta.z-=Woody*min(length(d.xy)*.11,26.0)*bend;
 return wind+weight*delta;
 )");
}
#endif
bool UForestPlantMaterial::Upgrade(UMaterial* Material)
{
#if WITH_EDITOR
 if(!Material)return false;
 UMaterialExpressionGetMaterialAttributes* Get=nullptr;
 UMaterialExpressionSetMaterialAttributes* Set=nullptr;
 TArray<UMaterialExpressionCustom*> Outputs;
 for(auto& E:Material->GetExpressions())
 {
  if(E->Desc==TEXT("ForestPlant_v3"))return false;
  if(E->Desc!=TEXT("ForestZoneEnvironment_v2"))continue;
  if(auto* N=Cast<UMaterialExpressionCustom>(E))Outputs.Add(N);
  if(auto* N=Cast<UMaterialExpressionGetMaterialAttributes>(E))Get=N;
  if(auto* N=Cast<UMaterialExpressionSetMaterialAttributes>(E))Set=N;
 }
 if(Outputs.IsEmpty() || (Material->bUseMaterialAttributes && (!Get || !Set)))return false;
 auto Source=[&](FName Name)->UMaterialExpression*
 {
  for(auto& I:Outputs[0]->Inputs)if(I.InputName==Name)return I.Input.Expression;
  return nullptr;
 };
 auto* Bounds=Source(TEXT("Bounds"));auto* Enabled=Source(TEXT("Enabled"));
 auto* Base=Cast<UMaterialExpressionTextureObjectParameter>(Source(TEXT("ZoneMask")));
 if(!Base || !Bounds || !Enabled)return false;
 auto* Plants=PlantNode<UMaterialExpressionTextureObjectParameter>(Material,-1800,700);
 Plants->ParameterName=TEXT("ForestPlantField");Plants->Texture=Base->Texture;Plants->SamplerType=Base->SamplerType;
 auto* Active=PlantNode<UMaterialExpressionScalarParameter>(Material,-1800,900);
 Active->ParameterName=TEXT("ForestPlantEnabled");Active->DefaultValue=0;
 auto* Woody=PlantNode<UMaterialExpressionScalarParameter>(Material,-1800,1100);
 Woody->ParameterName=TEXT("ForestWoody");Woody->DefaultValue=0;
 auto* Origin=PlantNode<UMaterialExpressionConstant3Vector>(Material,-2050,1300);
 Origin->Constant=FLinearColor::Black;
 auto* Pivot=PlantNode<UMaterialExpressionTransformPosition>(Material,-1800,1300);
 Pivot->TransformSourceType=TRANSFORMPOSSOURCE_Instance;Pivot->TransformType=TRANSFORMPOSSOURCE_World;
 Pivot->Input.Connect(0,Origin);
 auto* UV=PlantNode<UMaterialExpressionCustom>(Material,-1420,1280);
 UV->Inputs.Reset();UV->Code=PlantUV;UV->OutputType=CMOT_Float2;
 PlantInput(UV,TEXT("Pivot"),Pivot);PlantInput(UV,TEXT("Bounds"),Bounds);
 auto* Interp=PlantNode<UMaterialExpressionVertexInterpolator>(Material,-1100,1260);
 Interp->Input.Connect(0,UV);
 for(auto* Node:Outputs)
 {
  PlantInput(Node,TEXT("RootUV"),Interp);PlantInput(Node,TEXT("Active"),Active);
  Node->Code.ReplaceInline(TEXT("float Inside="),TEXT("UV=lerp(UV,RootUV,Active);\nfloat Inside="));
  const bool Color=Node->OutputType==CMOT_Float3;
  const bool Mask=Node->Code.Contains(TEXT("step(S.g"));
  if(!Color && !Mask)continue;
  PlantInput(Node,TEXT("Plants"),Plants);PlantInput(Node,TEXT("Woody"),Woody);
  int32 At=Node->Code.Find(TEXT("return "));
  if(At<0)return false;
  FString Code=Node->Code.Left(At)+TEXT("float4 p=Texture2DSampleLevel(Plants,PlantsSampler,saturate(UV),0)*Inside*Enabled*Active;\n");
  if(Color)Code+=TEXT(R"(
   float luminance=dot(V,float3(.2126,.7152,.0722));
   float3 leaf=lerp(V,luminance*float3(1.38,.59,.14),S.r);
   leaf=lerp(leaf,leaf*float3(.83,1.32,.74)+float3(.012,.035,.003),p.g);
   leaf=lerp(leaf,leaf*float3(.83,1.05,1.18),p.b);
   return lerp(leaf,luminance*float3(.43,.39,.34),p.a);
  )");
  else Code+=TEXT(R"(
   float3 patch=floor(Position.xyz/32.0);
   float drop=frac(sin(dot(patch,float3(12.9898,78.233,34.531)))*43758.5453);
   float keep=step(Woody*(.32*p.r+.70*p.a),drop);
   return V*step(S.g*DensityEnabled,Seed)*lerp(1.0,.72,S.r)*keep;
  )");
  Node->Code=Code;
 }
 auto* Rest=PlantNode<UMaterialExpressionWorldPosition>(Material,-1300,1510);
 Rest->WorldPositionShaderOffset=WPT_ExcludeAllShaderOffsets;
 auto* Time=PlantNode<UMaterialExpressionTime>(Material,-1300,1720);
 auto* Move=PlantNode<UMaterialExpressionCustom>(Material,-640,1050);
 Move->Inputs.Reset();Move->Description=TEXT("ForestPlant_v3");Move->Code=PlantMotion;Move->OutputType=CMOT_Float3;
 if(Get && Set)
 {
  PlantInput(Move,TEXT("Original"),Get,Get->CreateOrGetOutputAttribute(MP_WorldPositionOffset));
  if(!Set->ConnectInputAttribute(MP_WorldPositionOffset,Move))return false;
 }
 else
 {
  auto* Root=Material->GetExpressionInputForProperty(MP_WorldPositionOffset);
  if(!Root)return false;
  PlantInput(Move,TEXT("Original"),Root->Expression?Root->Expression:Origin,Root->OutputIndex);
  Root->Connect(0,Move);
 }
 PlantInput(Move,TEXT("Plants"),Plants);PlantInput(Move,TEXT("Bounds"),Bounds);
 PlantInput(Move,TEXT("Pivot"),Pivot);PlantInput(Move,TEXT("Enabled"),Enabled);
 PlantInput(Move,TEXT("Active"),Active);PlantInput(Move,TEXT("Woody"),Woody);
 PlantInput(Move,TEXT("Rest"),Rest);PlantInput(Move,TEXT("Seconds"),Time);
 return true;
#else
 return false;
#endif
}
