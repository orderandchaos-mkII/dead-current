// A read-only adapter for the public atlas and compiled gameplay data.
// An address, e.g. PF03, and a switch, e.g. @PF03, are different objects.
(() => {
  const {Fieldwork:book, Census:c, DCData:kit, AtlasContracts, PlatesH, PlatesP}=window;
  const traders={M:'Mara',V:'Vale',I:'Ion'};
  const districts={H:PlatesH,P:PlatesP};
  const stops=new Map();
  const gates=Object.fromEntries(Object.values(AtlasContracts).flat().map(g=>[g.code,g]));
  for(const [d,map] of Object.entries(districts)){
    for(const mark of map.markers){
      if(mark.layer==='switch'||mark.layer==='phone'||mark.layer==='exit'){
        stops.set((mark.layer==='switch'?'@':'')+mark.id,{d,id:mark.id,name:mark.name,x:mark.x,z:mark.z});
      }
    }
    for(const {access,address:addr,id,x,z,pin,use} of map.footprints){
      if(!addr||access!=='interior')continue;
      const name=pin?map.sites.find(s=>s.id===pin).name:use;
      stops.set(d+addr,{d,id,name,addr,x,z});
    }
  }
  const labels={
    Kill:'Personal kill', Extract:'Successful extraction', Donate:'Confirmed hand-in',
    World:'Completed action', File:'Evidence logged', Relay:'Banked stages'
  };
  const notes={
    Counters:'Extend the tracker or add a partial hand-in.',
    Event:'Listen for an existing encounter and attribute it to the raider.',
    Provenance:'Track where a particular unit of loot came from until extraction.',
    Interaction:'Author evidence in existing rooms and save each discovery.',
    World:'Add or change a working object, behaviour or encounter.',
    Ledger:'Save a new intermediate state between raids.'
  };
  const shortlist=['K1','T3','B3','F1','D2','L2','S2','R2','A3','P2','G3','C2'];
  for(const j of book.jobs) {
    j.giver=traders[j.trader];
    if(j.id==='D3')j.after=book.jobs.find(other=>other.id==='D2');
    j.familyInfo=book.families.find(x=>x.code===j.family);
    j.stops=j.route.map(key=>{
      const site=stops.get(key);
      if(!site)throw Error(j.id+' missing site '+key);
      return site;
    });
    j.test=shortlist.includes(j.id);
    j.maps=[...new Set(j.stops.map(s=>s.d))];
    j.scope=j.maps.length===2?'Both districts':j.maps.length===1?districts[j.maps[0]].name:'Either district';
    j.search=[j.id,j.name,j.why,j.task,j.retry,j.giver,j.scope,j.familyInfo.title,labels[j.proof],
      gates[j.gate].name,j.after?.name,...j.stops.map(s=>[s.name,s.addr].join(' '))].join(' ').toLowerCase();
  }
  const forms=c.forms.map((f,i)=>{
    const report=kit.reports[f.report];
    const [a,b,w]=f.chance.map(x=>x/100);
    const unique=a+b-a*b;
    return {...f,i,plate:report[7],unique,both:a*b,empty:(1-a)*(1-b)*(1-w),
      loot:f.parts.map(n=>({...kit.items[n],...kit.harvest.parts[n]})),
      pH:c.H.population[i],pP:c.P.population[i]};
  });
  // The lab pays the counter value immediately, then a one-time completion
  // bonus. Compare offers at a neutral market, with no shared whorls.
  const trays={D1:[0,1,1,2],D2:[0,4,4,1],D3:[0,4,4,2],D4:[4,14,2,1]};
  for(const job of book.jobs.filter(j=>j.family==='D')){
    const [first,end,species,units]=trays[job.id];
    const pool=forms.slice(first,end);
    const subtotal=high=>pool
      .map(f=>high?Math.max(...f.quote):Math.min(...f.quote))
      .sort((a,b)=>high?b-a:a-b)
      .slice(0,species).reduce((sum,offer)=>sum+units*offer,0);
    job.trade={low:subtotal(false),high:subtotal(true)};
  }
  // A successful return may bring one part or both. The two rolls share one
  // encounter and one extraction. Keep the tail in a single "enough" bin.
  function chance(p,n,need=1,double=0){
    if(n<=0||p<=0)return 0;
    if(need===1)return p===1?1:-Math.expm1(n*Math.log1p(-p));
    const combine=(a,b)=>{
      const out=Array(need+1).fill(0);
      for(let i=0;i<a.length;i++)for(let j=0;j<b.length;j++)
        out[Math.min(i+j,need)]+=a[i]*b[j];
      return out;
    };
    let result=[1],run=[1-p,p-double,double];
    while(n>0){
      if(n%2)result=combine(result,run);
      n=Math.floor(n/2);
      if(n)run=combine(run,run);
    }
    return Math.min(1,result[need]);
  }
  function median(p,need=1,double=0){
    if(p<=0)return null;
    let lo=0,hi=1;
    while(chance(p,hi,need,double)<.5)hi*=2;
    while(lo+1<hi){
      const mid=Math.floor((lo+hi)/2);
      if(chance(p,mid,need,double)<.5)lo=mid;else hi=mid;
    }
    return hi;
  }
  const risk=n=>Math.max(kit.harvest.floor,kit.harvest.start-Math.floor(n/kit.harvest.interval));
  Object.assign(book,{gates,stops,districts,traders,labels,notes,shortlist,forms,chance,median,risk});
})();
