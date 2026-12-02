// Headless balance simulation of the browser version: node tools/sim/balance_sim.js
const fs=require('fs');const vm=require('vm');const path=require('path');const B=f=>fs.readFileSync(path.join(__dirname,'../../browser',f),'utf8');
const el=()=>({getContext:()=>new Proxy({},{get:()=>()=>{},set:()=>true}),width:640,height:640,innerHTML:'',prepend(){},appendChild(){},removeChild(){},childNodes:[],style:{},classList:{toggle(){}},dataset:{}});
const c={window:{addEventListener(){}},location:{hash:'',pathname:'',search:''},history:{replaceState(){}},localStorage:{getItem:()=>null,setItem(){}},document:{getElementById:el,createElement:el,querySelectorAll:()=>[]},performance:{now:()=>0},requestAnimationFrame(){},Math,console,JSON,String,Object};
vm.createContext(c);
vm.runInContext(B('settings.js')+B('data.js')+B('sprites.js')+B('sprite-variants.js')+B('game.js')+`
;const N=1000;let timeouts=0,dur=0,maxStreak=0;const cw={},cg={};
for(let r=0;r<N;r++){ while(winner===null){update(0.02)} 
 dur+=elapsed; if(elapsed>=TIME_LIMIT)timeouts++;
 teams.forEach((t,s)=>t.members.forEach(m=>{cg[m.cls]=(cg[m.cls]||0)+1; if(s===winner)cw[m.cls]=(cw[m.cls]||0)+1}));
 maxStreak=Math.max(maxStreak,teams[winner].wins);
 intermission=0;update(0.02);}
console.log('avg',(dur/N).toFixed(1)+'s','timeouts',timeouts,'maxStreak',maxStreak,'leaders',boards.leaders.length,'losers',boards.losers.length);
for(const k in cg)console.log(k,'win%',(100*(cw[k]||0)/cg[k]).toFixed(0),'games',cg[k]);
// Each monster vs 400 fresh random teams (monster on either side, no champion carry-over).
for(const cls of MONSTER_CLASSES){let w=0,t=0,d=0;const M=400;
 for(let i=0;i<M;i++){const m=randomMonster();m.members[0].cls=cls;const side=i%2;
  teams=side?[randomTeam(),m]:[m,randomTeam()];startRound();
  while(winner===null){update(0.02)} if(winner===side)w++; d+=elapsed; if(elapsed>=TIME_LIMIT)t++;}
 console.log('vs team:',cls,'win%',(100*w/M).toFixed(0),'avg',(d/M).toFixed(1)+'s','timeouts',t);}`,c);
