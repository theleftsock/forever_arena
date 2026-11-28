#include "game.h"
#include <map>
int main(int argc,char**argv){ srand48(argc>1?atoi(argv[1]):1); gameBegin();
 int N=1000, timeouts=0, maxStreak=0; double dur=0; int cg[5]={0},cw[5]={0};
 for(int r=0;r<N;r++){ while(winner<0) gameUpdate(0.02f);
   dur+=elapsed; if(elapsed>=TIME_LIMIT) timeouts++;
   for(int s=0;s<2;s++) for(int i=0;i<2;i++){ int c=teams[s].m[i].cls; cg[c]++; if(s==winner) cw[c]++; }
   maxStreak=std::max<int>(maxStreak,teams[winner].wins);
   intermission=0; gameUpdate(0.02f); }
 printf("avg %.1fs timeouts %d maxStreak %d leaders %d losers %d\n",dur/N,timeouts,maxStreak,nLeaders,nLosers);
 for(int c=0;c<5;c++) printf("%s win%% %.0f\n",CLASSES[c].label,100.0*cw[c]/cg[c]);
 printf("leader0 %s %u | loser0 %s by %s R%u\n",leaders[0].name,leaders[0].wins,losers[0].name,losers[0].beatenBy,losers[0].round);
 printf("log: %s\n", logLines[(logHead+LOG_LINES-1)%LOG_LINES]);
}
