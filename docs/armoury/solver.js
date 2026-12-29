// One edge per available part in each socket. Positive node IDs point to
// branches. Zero is forbidden. A negative ID holds an encoded native value.
(function(global){
'use strict';
function workbench(db){
  const {nodes,frames,keys,retention}=db;
  const items=new Map(db.items.map(item=>[item.id,item]));
  const hosts=new Map(frames.map(frame=>[frame.id,frame]));
  const item=id=>items.get(id);
  const host=id=>hosts.get(id);
  const name=id=>item(id)?.name||'Standard';
  const sockets=['Sight','Core','Muzzle','Chip','Rail','Grip','Foregrip','Stock','Barrel','Mag mod','Coil','Ammo'];
  const ammoSlot=sockets.length-1,coilSlot=ammoSlot-1;
  const supported=(frame,s)=>host(frame).slots[s].length>1;
  function stock(frame){
    return {frame,parts:host(frame).slots.map((values,s)=>values[s===ammoSlot?1:0])};
  }
  function input(f,parts){
    if(!f||!Array.isArray(parts)||parts.length!==sockets.length)return;
    const a=f.slots.map((values,s)=>1+values.indexOf(parts[s]));
    if(a.every(Boolean))return a;
  }
  function walk(n,a){
    while(n>0){
      const row=nodes[n];
      n=row[a[row[0]]];
    }
    return n;
  }
  function valid(build){
    const f=host(build?.frame);
    const a=f&&input(f,build.parts);
    return !!a&&walk(f.root[0],a)===-1;
  }
  function read(build){
    const f=host(build?.frame);
    const a=f&&input(f,build.parts);
    if(!a||!walk(f.root[0],a))return;
    const r={};
    for(let k=1;k<keys.length;k++)r[keys[k]]=(-1-walk(f.root[k],a))/10000;
    r.kg=(item(f.id).grams+build.parts.reduce((g,x,s)=>g+(x?item(x).grams*(s===ammoSlot?r.units:1):0),0))/1000;
    r.rpm=3600/r.ticks;
    return r;
  }
  function at(r,d){
    const u=(d-10)/Math.max(1,r.range-10);
    const t=Math.min(retention.length-1,Math.max(0,u*64)),i=Math.floor(t);
    const factor=(retention[i]+((retention[i+1]??retention[i])-retention[i])*(t-i))/1000000;
    return {power:r.power*factor,drop:r.arc*(d/r.range)**2,radius:r.radius*d/10,factor};
  }
  function space(frame,locked={}){
    const f=host(frame);
    const memo=new Map([[0,0],[-1,1]]);
    const allows=(s,j)=>locked[s]===undefined||locked[s]===f.slots[s][j-1];
    function count(n){
      if(memo.has(n))return memo.get(n);
      const row=nodes[n];let c=0;
      for(let i=1;i<row.length;i++)if(allows(row[0],i))c+=count(row[i]);
      memo.set(n,c);
      return c;
    }
    const size=count(f.root[0]);
    function get(index){
      if(!Number.isInteger(index)||index<0||index>=size)return;
      const parts=[];
      let n=f.root[0];
      while(n>0){
        const row=nodes[n],s=row[0];
        for(let j=1;j<row.length;j++){
          if(!allows(s,j))continue;
          const branch=count(row[j]);
          if(index<branch){
            parts.push(f.slots[s][j-1]);n=row[j];break;
          }
          index-=branch;
        }
      }
      return {frame,parts};
    }
    // Solve the product of the legal DAG with just the readings needed
    // for the requested goal. Ties preserve the player's existing choices.
    function best(previous,goal='fit'){
      if(!size)return;
      const [fields,score]=goals[goal]||goals.fit;
      const last=new Map(),base=stock(frame).parts;
      function visit(state){
        const k=state.join('.');
        if(last.has(k))return last.get(k);
        let choice;
        if(state[0]<0){
          choice={score:score(...state.slice(1).map(t=>(-1-t)/10000)),cost:0,parts:[]};
        }else{
          const row=nodes[state[0]],s=row[0];
          const want=s===ammoSlot&&!f.slots[s].includes(previous.parts[s])?base[s]:previous.parts[s];
          for(let j=1;j<row.length;j++){
            if(!allows(s,j)||!count(row[j]))continue;
            const next=state.map(t=>t>0&&nodes[t][0]===s?nodes[t][j]:t);
            const child=visit(next);
            const id=f.slots[s][j-1];
            const cost=child.cost+(id===want?0:id===base[s]?100:101);
            if(!choice||child.score>choice.score||child.score===choice.score&&cost<choice.cost)
              choice={cost,score:child.score,parts:[id,...child.parts]};
          }
        }
        last.set(k,choice);
        return choice;
      }
      const row=visit([f.root[0],...fields.map(k=>f.root[keys.indexOf(k)])]);
      return {frame,parts:row.parts};
    }
    return {size,get,best};
  }
  const goals={
    fit:[[],()=>0], power:[['power'],p=>p], quiet:[['sound','kick'],(v,k)=>-100*v-k],
    reach:[['range'],r=>r], control:[['kick'],k=>-k],
    burst:[['power','ticks'],(p,t)=>p*60/t],
    sustained:[['power','ticks','capacity','reload'],(p,t,m,r)=>p*m/((m-1)*t/60+r)]
  };
  function edit(b,s,id,locked={}){
    if(locked[s]!==undefined&&locked[s]!==id)return;
    return space(b.frame,{...locked,[s]:id}).best(b);
  }
  function layers(b){
    const k=item(b.frame).key,parts=b.parts;
    const keys=[{s:-1,k:parts[0]?k+'.body':k,replaced:!!parts[coilSlot]}];
    for(const s of [7,8,coilSlot,2,5,6,9,1,0,3,4]){
      if(!parts[s]||parts[s]===20)continue;
      keys.push({s,k:k+'.'+item(parts[s]).key+(s===0&&parts[3]===20?'.Glass':s===2&&parts[8]===93?'.Lance':'')});
    }
    return keys;
  }
  // Each piece has one straight path out of its seat. The web viewer and
  // the film renderer split the same faces, including both halves of a clamp.
  function sections(mount,{s,k,replaced}){
    const path=mount.travel[s]||[0,0,0];
    const range=([first,n])=>i=>i>=first&&i<first+n;
    function part(section,include,travel=path,release=0,opening=0){
      return {s,k,section,include,travel,release,opening};
    }
    if(s===-1&&mount.feed){
      const feed=range(mount.feed);
      const coil=mount.coil?range(mount.coil):()=>false;
      const parts=[part('body',i=>!feed(i)&&!coil(i)),{...part('feed',feed,mount.feed.slice(2)),s:9}];
      if(mount.coil&&!replaced)parts.push({...part('coil',coil,mount.travel[coilSlot]),s:coilSlot});
      return parts;
    }
    if(s===0||s===6){
      const jaw=range(mount.jaw);
      return [part('jawL',(i,y)=>jaw(i)&&y<0,path,mount.release,-mount.opening),
        part('jawR',(i,y)=>jaw(i)&&y>0,path,mount.release,mount.opening),
        part('seat',i=>!jaw(i),path,mount.release)];
    }
    if(s===5||k.endsWith('.Drum')||k.endsWith('.Reservoir')){
      return [part('right',(_,y)=>y>0,[path[0],-path[1],path[2]]),part('left',(_,y)=>y<0)];
    }
    return [part(s===-2?'glove':'')];
  }
  function limitTitle(t){
    return typeof t==='string'?Array.from(t.normalize('NFC').replace(/[\x00-\x1F\x7F-\x9F\u202A-\u202E\u2066-\u2069]/g,'').trim()).slice(0,48).join(''):'';
  }
  function code(b,title=''){
    const t=limitTitle(title);
    return ['v1',b.frame,b.parts[ammoSlot],...b.parts.slice(0,ammoSlot)].join('.')+(t?'?name='+encodeURIComponent(t):'');
  }
  function parse(str){
    if(typeof str!=='string'||str.length>1800)return;
    const [row,query,...more]=str.trim().split('#').pop().split('?');
    if(more.length||!/^v1(?:\.(?:0|[1-9]\d{0,2})){11,13}$/.test(row))return;
    const [frame,ammo,...parts]=row.split('.').slice(1).map(Number);
    while(parts.length<ammoSlot)parts.push(0); // Factory magazine and coil for earlier links.
    const b={frame,parts:[...parts,ammo]};
    if(valid(b))return {build:b,title:limitTitle(new URLSearchParams(query).get('name'))};
  }
  return {db,item,host,sockets,ammoSlot,coilSlot,name,supported,stock,input,walk,valid,read,at,space,edit,layers,sections,code,parse,limitTitle};
}
if(typeof module!=='undefined')module.exports=workbench;
else global.bench=workbench(global.DCArchive);
})(globalThis);
