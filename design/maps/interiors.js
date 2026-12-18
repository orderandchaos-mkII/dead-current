// Before blockout. Front is the wall beside the camera. Values in metres
// from the far left corner when looking into the room. Steps are paired
// across floors. Door positions measure from the west or north ends.
'use strict'
const Interiors=(()=>{
  // low counter, closed stock, water, plant, through wall, stair
  const bench=(...p)=>['work',...p],stack=(...p)=>['rack',...p],tank=(...p)=>['drum',...p]
  const well=(...p)=>['water',...p],wall=(...p)=>['wall',...p],stair=(...p)=>['stair',...p]
  const rows=(fn,n,dx,dy,x,y,w,h)=>Array.from({length:n},(_,i)=>fn(x+i*dx,y+i*dy,w,h))
  const door=(side,at,width,label)=>({side,at,width,label})
  const floor=(level,name,doors,objects)=>({level,name,doors,objects})
  const base=(...p)=>floor('G',...p)
  const up=(...p)=>floor('1',...p)
  const down=(...p)=>floor('B1',...p)
  const data={
    K01:[
      base('Cold room',[door('N',21,2.4,'Freezer'),door('W',6,2,'Returns hatch')],[
        ...rows(tank,3,5,0,6,.6,3,2),stack(2,11,5,8),stack(4,20,6,4),bench(10,13,2,7),
        stack(23,13,7,8),wall(25,0,.36,6),wall(25,8,.36,3),wall(25,11,9,.36),bench(28,6,5,1),stair(30,1,2,4)
      ]),
      up('Shift office',[door('E',22,1.8,'Outside fire stair')],[
        well(1,1,24,24),wall(26,9,5,.25),bench(26,12,2,7),stack(32,14,1,4),stair(30,1,2,4)
      ])
    ],
    K02:[
      base('Bond cage',[door('W',15,2,'Wicket'),door('N',8.7,3.4,'Forklift breach')],[
        stack(2,2,2,7),stack(12,2,2,7),stack(16,2,2,7),stack(10,15,2.5,3),stack(13,12,2,9),stack(16,12,1,9),bench(2,17,4,1.6),
        wall(1,11,6,.3),wall(7,11,.3,6),wall(7,19,.3,5),bench(2,19,1,4)
      ])
    ],
    K03:[
      base('Wash house',[door('N',6.2,1.8,'Boilers')],[
        ...rows(tank,3,0,2.8,1,5,2.2,2.1),tank(8,1,2.2,2.2),stack(9.4,5,1.3,3),
        bench(7,11,3,1.6),bench(.5,1,3,1.25)
      ])
    ],
    K04:[
      base('Signal room',[door('W',4,1.8,'Cable run'),door('E',8,1.8,'Mesh wicket')],[
        bench(12,2,1.5,10),...rows(stack,2,0,2.6,15,1,2,2),stack(15,5.85,2,1.08),stack(15,9.13,2,2),wall(5,0,.35,6),wall(5,8,.35,2),
        stack(1,1,3,2),stair(1,10,3,1.5)
      ]),
      down('Cable exchange',[door('W',6,2,'Under the fence')],[
        stair(1,10,3,1.5),wall(5,0,.35,8),wall(7,8,11,.35),stack(9,2,1.5,4),stack(14,2,1.5,4),
        bench(10,10,7,1.5)
      ])
    ],
    K05:[
      base('Hay floor',[door('N',5,3,'Hay chute'),door('E',12,2,'Stile')],[
        ...rows(stack,2,0,4.2,1,9,4,3.9),stack(4,6,5,2.3),bench(11,14,4,1.8),
        stair(12,2,2,4),stack(1,2,2,3)
      ]),
      up('Tackle loft',[door('N',2,2,'Hay window')],[
        well(1,6,9,12),stair(12,2,2,4),bench(5,1,4,2),stack(13,12,2,6)
      ])
    ],
    K06:[
      base('Press hall',[door('N',17,2,'Fire door'),door('E',16,2.2,'Belt trench')],[
        tank(1,15,9,9),stack(3,6,5,7),stack(17,12,4,7),bench(16,21,6,1.5),
        wall(12,4,3,.35),wall(19,4,7,.35),stair(22,7,2,5)
      ]),
      down('Drive shaft',[door('E',21,2,'Crane apron')],[
        stair(22,7,2,5),wall(17,13,5,.4),wall(17,0,.4,13),well(0,0,17,19),tank(18,15,3,3),
        ...rows(bench,3,4,0,2,23,3.5,1.4)
      ])
    ],
    K07:[base('Scale booth',[door('W',4.6,1.4,'Lower stair'),door('N',4,2,'Toll window')],[
      bench(2.65,1.5,3.9,1),bench(5.55,2.5,1,2.6),stack(.4,.4,1,2.6)
    ])],
    K08:[base('Pressure bay',[door('E',6,2,'Outlet stair'),door('W',6.8,1.8,'Duct stair')],[
      tank(8,4,4,4),stack(10,8,2.4,1),stack(8,2,4,2),bench(.7,9,2.6,1.5),wall(4,0,.35,5.8)
    ])],
    K09:[
      base('Ticket hall',[door('W',5,4,'Ferry ramp'),door('N',50,2.4,'Back passage')],[
        ...rows(bench,5,0,3,5,4,11,1.2),...rows(bench,3,0,3,18,10,5,1.2),...rows(tank,4,2.7,0,25,10,1.5,1.5),
        wall(20,7,10,.4),wall(33,7,5,.4),wall(37,7,.4,16),bench(38,11,7,1.6),
        wall(46,5,.4,18),wall(53,0,.4,15),stair(55,3,3,5),stack(39,17,4,5)
      ]),
      up('Departure lounge',[door('W',4,2,'Fire stair')],[
        stair(55,3,3,5),well(15,9,34,13),...rows(bench,4,9,0,12,4,6,1.3),stack(3,10,7,9),
        wall(51,12,9,.3)
      ])
    ],
    K10:[
      base('Projection counter',[door('N',4,2,'Bin alley'),door('E',7,2,'Stair door')],[
        bench(8.5,5,1.3,11),...rows(stack,4,0,2.3,11,8,2,2),wall(0,4,6,.32),
        stair(1,8,2,5),wall(4,6,.3,10),bench(7,.75,5,1.4)
      ]),
      up('Projection room',[door('E',5,2,'Gallery')],[
        stair(1,8,2,5),wall(4,0,.3,6),wall(4,9,.3,8),bench(7,11,4,2),tank(8,5,2,2),stack(1,1,2,5)
      ])
    ],
    K11:[
      base('Air lock',[door('N',10.5,2.2,'Pipe trench'),door('E',7,2.4,'Decon steps')],[
        wall(0,8,9,.45),wall(12,8,5,.45),wall(7,0,.36,5),wall(7,11,.36,5),
        ...rows(stack,3,0,1.6,17.8,10,3,1.35),stair(2,1,2.5,5),bench(14,2,5,1.45)
      ]),
      down('Ward tunnel',[door('N',18,2,'Clinic garden')],[
        stair(2,1,2.5,5),wall(6,0,.4,11),wall(10,6,6,.4),wall(10,6,.4,8),
        ...rows(bench,3,0,2.65,12,8,5,1.75),stack(8,1,3,3)
      ])
    ],
    K12:[
      base('Crane cab',[door('W',3,2,'Hoist walk')],[
        bench(8,2,19,1.6),tank(2,7,3,3),tank(6,7,3,3),bench(19,7,8,2),
        wall(6,0,.4,4),stair(10,8,3,2)
      ]),
      down('Motor shed',[door('E',6,2,'Graving dock')],[
        stair(10,8,3,2),...rows(tank,5,4.5,0,3,1,3.5,3.5),stack(21,8,7,3)
      ])
    ],
    S01:[base('Weigh shed',[door('N',6,2,'Wood store'),door('E',24,5,'Kilns')],[
      bench(1.5,15,3.4,5),stack(9,9,5,5),stack(11,3,4,5),stack(1,1,3,7),wall(0,11,4,.3),wall(8,11,1,.3),tank(2,24,2,2)
    ])],
    S02:[base('Threshing floor',[door('N',13,3,'Loading breach'),door('E',6,2,'Stile')],[
      stack(1,5,3,9),stack(5,3,4,3),bench(6,9,1.5,4),...rows(tank,3,0,2,14,8,1.9,1.9),
      stack(16,9,1,6)
    ])],
    S03:[
      base('Parish hall',[door('N',16,1.8,'Sanctuary'),door('W',9,2,'Vestry')],[
        ...rows(bench,4,0,2.25,7,6,7,1.05),...rows(bench,4,0,2.25,18,6,7,1.05),
        bench(9,1,5,1.3),bench(18,1,5,1.3),wall(5,0,.45,7),wall(5,11,.45,7),
        wall(26,0,.45,13),stair(28,10,2,6),stack(28,2,3,5)
      ]),
      up('Bell gallery',[door('N',26,2,'Repaired roof')],[
        stair(28,10,2,6),well(1,1,23,16),tank(26,3,4,4),wall(25,8,4,.3)
      ])
    ],
    S04:[
      base('Loft room',[door('E',5,1.7,'Cellar rail'),door('W',4,1.5,'Garden')],[
        bench(5,1,6,1.6),bench(7,3,2,1.3),stack(13,8,2,4),stair(2,8,2,4),wall(4.4,7,.34,7)
      ]),
      down('Cool store',[door('E',10,2,'Old orchard')],[
        stair(2,8,2,4),stack(1,1,14,2),bench(1,5,10,1.6),stack(7,10,3,3)
      ])
    ],
    S05:[
      base('Intake gallery',[door('N',7,1.8,'Inspection stair'),door('E',13,1.7,'Drain stair')],[
        stack(1,7,6,9),tank(1,2,4,4),tank(14,3,6,6),bench(15,10,6,1.3),
        stair(14,15,6,2)
      ]),
      down('Below the elbows',[door('W',16,2,'Low sill')],[
        stair(14,15,6,2),well(1,1,20,11),tank(3,13,4,4),wall(9,12,.35,5),bench(10,13,3,1.4)
      ])
    ],
    S06:[base('Chain house',[door('N',5.6,2,'Grated walk'),door('E',6,1.6,'Road stair')],[
      well(0,0,3,9),tank(3.2,3,1,2),stack(7,1,1.7,3),bench(7,7.5,1.6,1)
    ])],
    S07:[
      base('Flooded nave',[door('W',5,2.7,'Bell stair'),door('E',12,3.6,'Washed wall')],[
        bench(5,1.4,5.5,1),...rows(bench,4,0,2.3,3,6,3.5,.95),...rows(bench,4,0,2.3,9.5,6,3.5,.95),
        stair(.5,9,1.8,5),stair(13,1,1.8,5)
      ]),
      up('Organ loft',[],[stair(.5,9,1.8,5),stair(13,1,1.8,5),well(3,3,9,9),bench(5,14,6,1.5)])
    ],
    S08:[base('Saw pit',[door('E',4,1.7,'Bark stair'),door('W',7,1.8,'Belt stair')],[
      bench(4,5,5,9),tank(9,5,2.8,3),stack(.5,11,2,5),stack(12,10,3,6),bench(2,1,6,1.4)
    ])],
    S09:[
      base('Weir controls',[door('W',7,2,'Chain stair'),door('E',10,2,'First aid')],[
        bench(2,2,7,3),stack(12,4,4,4),stair(2,10,4,2),bench(12,12,4,1.35)
      ]),
      down('Wheel pit',[door('N',14,2,'Overflow')],[
        stair(2,10,4,2),tank(6,2,6,6),well(0,1,5,7),bench(15,5,2,7)
      ])
    ],
    S10:[base('Cooper’s shop',[door('N',7,2.2,'Harbour passage'),door('E',9,1.7,'Terrace stair')],[
      bench(.8,1,2.3,6),...rows(tank,3,0,2.1,1.38,8,2,2),stack(8,10,2.2,5),bench(3.3,4,2,1.45)
    ])],
    S11:[
      base('Winch room',[door('N',9,2,'Winch step'),door('E',6,1.8,'Slip step')],[
        tank(1,6,4,5),stack(1,1,5,3),bench(10,8,1.5,4),bench(10,2,3,1),stair(8.1,8.5,1.42,2.6)
      ]),
      down('Under the pier',[door('W',4,1.8,'Fender ladder')],[
        stair(8.1,8.5,1.42,2.6),well(0,5.3,6.7,8.7),well(0,0,14,2.5),
        well(10.7,5.3,3.3,8.7),tank(3,2.6,.7,.7),tank(7,9.2,.65,.65)
      ])
    ],
    S12:[base('Packing line',[door('N',28,4,'Loading bay'),door('W',10,2,'Salt racks')],[
      ...rows(bench,3,0,5,5,3,12,2),bench(24,2,2.6,16),...rows(tank,3,0,5,30,2,4,4),
      stack(3,15,7,3),stack(37,8,2,11)
    ])]
  }
  function plan(pin,which=0){
    const [room,entry,side]=RoomsFor(pin)
    const b=pin.building
    const turn='SWNE'.indexOf(side)
    const w=turn%2?b.h:b.w,h=turn%2?b.w:b.h
    const item=data[pin.id][which]
    const doors=which===0?[door('S',w/2,w>18?3:2,entry),...item.doors]:item.doors
    return {...item,w,h,doors,turn,room}
  }
  function RoomsFor(pin){
    const catalogue=typeof module!=='undefined'?require('./rooms.js'):Rooms
    return catalogue[pin.id[0]][Number(pin.id.slice(1))-1]
  }
  return {data,plan}
})()
if(typeof module!=='undefined')module.exports=Interiors
