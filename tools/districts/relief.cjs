// Long sections follow actual work. The crest of spoil beside a ditch
// continues along it, the glacis in front of a bunker curves around it.
// Coordinates are on the native survey. Width is the toe-to-crest run.
'use strict'
const lines={
 K:[
  ['Ice cut',8,48,[[160,59],[216,78],[268,86],[282,133],[281,180],[257,196]]],
  ['Rail cutting',4.2,21,[[260,143],[270,186],[298,241],[321,258],[374,272]]],
  ['Signal ridge',6.9,29,[[301,56],[375,71],[424,73],[467,103],[479,121]]],
  ['Orchard terrace',3.3,18,[[314,145],[351,136],[399,143],[458,138]]],
  ['Bond earthwork',3.4,23,[[125,214],[165,232],[183,252],[218,259]]],
  ['Ballast shoulder',2.4,14,[[286,295],[398,313],[442,302],[477,301]]],
  ['Threshing bank',2.7,25,[[111,425],[176,437],[241,448],[316,449],[386,458],[447,452]]],
  ['Orchard headland',3.3,18,[[147,496],[254,471],[298,465],[337,481],[398,481]]],
  ['Old field ditch',1.85,12,[[227,376],[257,394],[287,404],[329,409],[403,381]]],
  ['Granite quarry',10.4,54,[[510,69],[539,91],[581,97],[635,90],[680,86],[708,65]]],
  ['Pump bank',3.9,26,[[630,162],[615,210],[603,218],[545,226],[524,241]]],
  ['Rail spoil',2.7,18,[[514,308],[619,299],[741,309],[789,305],[835,301]]],
  ['Ferry approach',3.6,23,[[784,180],[814,183],[866,168]]],
  ['Bunker glacis',6.7,32,[[529,377],[551,351],[581,342],[619,351],[646,376],[647,416]]],
  ['Spoil tip',7.2,39,[[478,479],[532,463],[569,477],[635,480],[689,452],[695,409]]],
  ['Slip retaining bank',2.2,18,[[710,385],[724,428],[766,446],[793,453]]]
 ],
 S:[
  ['Black fell',12.6,66,[[100,66],[181,72],[230,82],[289,80],[339,71],[386,86],[469,96],[516,74]]],
  ['Kiln brow',5.7,32,[[121,118],[156,135],[191,147],[237,167],[279,163]]],
  ['Lodge spur',6.2,36,[[288,98],[304,126],[338,142],[370,134],[397,115]]],
  ['Charcoal terrace',3.4,22,[[138,225],[179,217],[238,217],[281,226],[296,243]]],
  ['Threshing bank',2.5,14,[[114,299],[179,279],[227,282],[270,265]]],
  ['Church hill',6.6,45,[[122,365],[163,350],[210,346],[264,330],[321,288],[366,265]]],
  ['Grave terrace',3.3,21,[[111,402],[184,412],[228,397],[278,371],[304,342]]],
  ['Outer bund',2.2,13,[[314,182],[349,203],[402,214],[427,201]]],
  ['Kiln spill',3.2,16,[[261,139],[235,177],[236,196]]],
  ['Race embankment',2.45,16,[[486,224],[540,212],[612,205],[640,216]]],
  ['Felling ridge',7.9,39,[[581,49],[639,92],[725,73],[781,89],[823,117],[861,122],[893,141]]],
  ['Mill terrace',5.2,31,[[697,157],[743,146],[794,143],[840,176],[870,212]]],
  ['Bridge spoil',3.65,22,[[499,182],[539,176],[552,185],[564,202],[599,218],[650,218],[696,242]]],
  ['Eastern levee',2.6,17,[[657,302],[713,318],[768,316],[816,321],[880,337]]],
  ['Chapel lookout',4.5,29,[[442,332],[494,343],[529,357],[560,361],[592,373]]],
  ['Silt dyke',2.7,17,[[382,390],[443,394],[514,388],[574,392]]],
  ['Gravel ridge',6.8,40,[[334,501],[408,470],[446,453],[490,450],[555,451],[580,430]]],
  ['Salt bank',2.25,21,[[690,419],[719,406],[749,387],[814,382],[883,371]]]
 ]
}
function relief(ctx,clear,band){
  const bed=new Float32Array(clear.length)
  ctx.ridges=lines[ctx.key]
  for(const [,high,radius,path] of ctx.ridges)for(let i=1;i<path.length;i++){
    const [x,y]=path[i-1],[u,v]=path[i]
    band({x,y},{x:u,y:v},radius,(k,d)=>{
      const t=d/radius
      bed[k]=Math.max(bed[k],high*(1-t*t*(3-2*t)))
    })
  }
  // Clamp the crossfall after cutting pads, to prevent hard spikes beside
  // a door or where two contours meet. Two sweeps enforce the grade bound
  // on both axes before sampling the same lattice as the player.
  const pitch=.255
  for(let z=0;z<550;z++)for(let x=0;x<1000;x++){
    const j=x+1000*z
    const drift=.64+.23*Math.cos(z*.113+x*.055)+.18*Math.sin(x*.073-z*.058)
    const grade=clear[j]
    bed[j]=Math.min(bed[j]+drift,grade*15)
    if(x)bed[j]=Math.min(bed[j],bed[j-1]+pitch)
    if(z)bed[j]=Math.min(bed[j],bed[j-1000]+pitch)
  }
  for(let j=bed.length-1;j>=0;j--){
    if(j%1000!==999)bed[j]=Math.min(bed[j],bed[j+1]+pitch)
    if(j+1000<bed.length)bed[j]=Math.min(bed[j],bed[j+1000]+pitch)
  }
  return bed
}
module.exports={lines,relief}
