'use strict'

// Collision for original Prop Kit models used in the street plans. Coordinates
// follow vehicles.cjs and roadside.cjs, before the instance transform.
// Each box gives x,z,width,depth,height,base and a penetrable surface flag.
module.exports = function propCover(id) {
  const boxes = []
  const solid = (x,z,w,d,h,y=0) => boxes.push([x,z,w,d,h,y,0])
  const sheet = (x,z,w,d,h,y) => boxes.push([x,z,w,d,h,y,1])
  const cabin = (w,rear,nose,sill,top) => {
    // Pair of side windows, windscreen and rear light. Leave the inside
    // hollow so a shot through two panes only loses the glass thickness.
    const z=(rear+nose)/2, depth=nose-rear
    for (const sign of [-1,1]) sheet(sign*w/2,z,.052,depth,top-sill,sill)
    for (const end of [rear,nose]) sheet(0,end,w,.055,top-sill,sill)
    solid(0,z,w,depth,.096,top)
  }
  switch (id) {
    case 'saloon':
      solid(0,-.03,1.77,4.48,.59,.31)
      for (const axle of [-1.403,1.396]) solid(0,axle,1.83,.55,.34)
      cabin(1.5,-1.24,.87,.90,1.34)
      break
    case 'van':
      solid(0,0,1.84,4.71,.7,.45)
      for (const axle of [-1.531,1.562]) solid(0,axle,2.02,.62,.48)
      solid(0,-1.04,1.79,2.6,1.18,1.15)
      cabin(1.71,.28,2.08,1.15,2.02)
      break
    case 'truck':
      solid(0,0,1.91,5.76,.42,.58)
      for (const axle of [-1.917,1.9]) solid(0,axle,2.27,.84,.6)
      solid(0,1.88,2.08,2.06,.99,.47)
      cabin(1.94,.91,2.68,1.46,2.52)
      // Dropsides and timber crates occupy different parts of the bed.
      solid(0,-1.03,2.24,3.74,.75,1.)
      solid(0,.72,2.14,.12,1.19,1.71)
      solid(.46,-.315,.864,1.26,.62,1.75)
      solid(-.46,-1.096,.864,1.26,.29,1.75)
      break
    case 'garbage-truck':
      solid(0,0,2.05,7.53,.45,.57)
      for (const axle of [-2.304,-1.112,2.617]) solid(0,axle,2.45,.83,.6)
      solid(0,2.73,2.25,2.08,.99,.47)
      cabin(2.11,1.82,3.58,1.46,2.53)
      solid(0,-.91,2.34,4.74,2.19,1.01)
      solid(0,-3.45,2.19,.66,1.84,1.01)
      break
    case 'motorbike':
      solid(0,-.05,.46,.57,.47,.32)
      solid(0,.21,.45,.44,.28,.70)
      for (const axle of [-.741,.741]) solid(0,axle,.17,.54,.63)
      sheet(0,-.45,.46,.89,.24,.61)
      break
    case 'phone-booth':
      // The +Z face is open. The phone itself sits on the rear wall.
      solid(0,-.325,.59,.33,.88,.96)
      sheet(0,-.49,1.06,.076,2.21,0)
      for (const s of [-1,1]) {
        sheet(s*.49,0,.076,1.04,.89,0)
        sheet(s*.49,0,.07,1.04,.20,1.94)
        for (const z of [-.49,0,.49]) sheet(s*.49,z,.076,.072,1.05,.89)
      }
      solid(0,0,1.2,1.19,.32,2.08)
      break
    default:
      return undefined
  }
  return {boxes}
}
