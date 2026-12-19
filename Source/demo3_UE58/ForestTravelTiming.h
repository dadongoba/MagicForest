#pragma once

// The walk and the story run concurrently. Arrival never discards an unread
// response; an explicit interaction may skip the remaining wait or reading.
struct FForestTravelTiming
{
 double Deadline=0,ReadUntil=0;
 bool Pending=false;
 void Start(double Now){Deadline=Now+12.;ReadUntil=0;Pending=true;}
 bool Accept(double Now) const{return Pending && Now<Deadline;}
 bool Expired(double Now) const{return Pending && Now>=Deadline;}
 void Publish(double Now,int Characters,bool English)
 {
  const double Seconds=Characters/(English?26.:9.);
  ReadUntil=Now+(Seconds<4.?4.:Seconds>15.?15.:Seconds);
  Pending=false;
 }
 bool CanTalk(double Now,bool Skip) const{return Skip || (!Pending && Now>=ReadUntil);}
};
