#include "game.h"
#include <map>
// Native run of the ESP game logic: 1000 king-of-the-hill rounds, then each monster vs 400 fresh teams.
// The monster test builds teams through the normal flow (gameNewTeams) and rerolls until the
// challenger is the wanted monster, so it uses only the public game API.
int main(int argc,char**argv){ srand48(argc>1?atoi(argv[1]):1); titleEvery=0; gameBegin();
 int N=1000, timeouts=0, maxStreak=0; double dur=0; int cg[CLS_COUNT]={0},cw[CLS_COUNT]={0};
 for(int r=0;r<N;r++){ while(winner<0) gameUpdate(0.02f);
   dur+=elapsed; if(elapsed>=TIME_LIMIT) timeouts++;
   for(int s=0;s<2;s++) for(int i=0;i<teams[s].n;i++){ int c=teams[s].m[i].cls; cg[c]++; if(s==winner) cw[c]++; }
   maxStreak=std::max<int>(maxStreak,teams[winner].wins);
   intermission=0; gameUpdate(0.02f); }
 printf("avg %.1fs timeouts %d maxStreak %d leaders %d losers %d\n",dur/N,timeouts,maxStreak,nLeaders,nLosers);
 for(int c=0;c<CLS_COUNT;c++) if(cg[c]) printf("%s win%% %.0f games %d\n",CLASSES[c].label,100.0*cw[c]/cg[c],cg[c]);
 printf("leader0 %s %u | loser0 %s by %s R%u\n",leaders[0].name,leaders[0].wins,losers[0].name,losers[0].beatenBy,losers[0].round);
 printf("log: %s\n", logLines[(logHead+LOG_LINES-1)%LOG_LINES]);
 for(int c=HERO_COUNT;c<HERO_COUNT+MONSTER_COUNT;c++){ int w=0,t=0; double d=0; const int M=400;
   for(int i=0;i<M;i++){ do gameNewTeams(); while(teams[1].n!=1||teams[1].m[0].cls!=c);
     while(winner<0) gameUpdate(0.02f); if(winner==1)w++; d+=elapsed; if(elapsed>=TIME_LIMIT)t++; }
   printf("vs team: %s win%% %.0f avg %.1fs timeouts %d\n",CLASSES[c].label,100.0*w/M,d/M,t); }
}
