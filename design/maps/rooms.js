// Names match the visible room. The third field is the side of the
// entrance on the plan, from the perspective of someone walking in.
const Rooms={
  K:[
    ['Cold room','Strip curtain','S','The pallet and compressor split the room into two lanes. The supervisor can see the floor through the high window.','The small freezer door has a red leak round its edge. The returns hatch is behind the cases.'],
    ['Bond cage','Lorry shutter','S','The shelving hides the back of the cage from the court. Boots will ring on the empty steel decking.','An open strip under the shutter gives the yard a low view inside. Use the side wicket or the damaged divider.'],
    ['Wash house','Arcade door','E','The bank of washers screens the tiled passage. One dry chair faces a drum still full of water.','The arcade is behind you. Go straight through for the boiler yard.'],
    ['Signal room','Van gate','S','The screens light up the operator. The equipment rack breaks the view from the entrance.','The cable chase drops to the left of the consoles. The spare key cabinet hangs by the mesh wicket.'],
    ['Hay floor','Tractor gate','W','The bales make a blind pocket beneath the tackle. A bad board gives a little before it breaks.','Slip out through the chute or climb past the hanging hook to the loft.'],
    ['Press hall','Press delivery','S','The stopped flywheel covers the left aisle. A line of light across the floor gives away the last step.','The fire door leads back to the yard. The belt trench runs beneath the plant.'],
    ['Scale booth','Clerk’s door','E','The desk looks down the entire weighbridge. The road can see the green terminal through three panes of glass.','Take the side door down to the walk or vault through the broken toll window.'],
    ['Pressure bay','Bay gate','N','A blue cast-iron pump fills the bay. Every time the pump stops the rest of the canal comes back into earshot.','Go round the motor to the duct stair. The other stair drops to the outlet.'],
    ['Ticket hall','Queue entrance','S','Turnstiles split the waiting room. A broken chair keeps the side grille open.','Leave by the ramp or take the staff corridor back to the stone bins.'],
    ['Projection counter','Delivery gate','E','The counter runs the length of the room. A stack of dead sets faces a single working screen.','A pink door leads into the back lane. The projection stair turns above the entrance.'],
    ['Air lock','Ambulance ramp','N','The wheel door masks the first turn. A steady draught pulls the pink fog through the seal.','Cut back to the ramp or follow the pipe through to the decontamination stair.'],
    ['Crane cab','Gantry stair','N','A row of levers faces the ship’s bow. The reflection in the glass gives away movement behind the desk.','One door leads past the hoist motor to the access walk. A second stair returns to the yard.']
  ],
  S:[
    ['Weigh shed','Cart opening','E','A beam scale hangs over the chopping block. The sacks stop short of a small green door.','Go out to the kilns or pass through the wood store to the row of cottages.'],
    ['Threshing floor','Wagon gate','W','The hanging sacks hide anyone moving along the wall. Barrels leave just enough room to pass.','Use the loading breach or squeeze past the casks to the stile.'],
    ['Parish hall','Porch','E','A strip of light across the pews comes from the bell stair. The flooded chapel window is visible through the tower.','Take the vestry door to the graves or go back to the seawall.'],
    ['Loft room','Porch drive','S','Between the timbers a small radio plays to a single chair. Light leaks between the boards under the eaves.','The porch is behind you. Open the floor hatch for the cellar.'],
    ['Intake gallery','Motor ramp','S','An overhead pipe nearly brushes the catwalk. The machine can hide a whole patrol from the entry.','The grating leads towards the inspection stair. A second flight goes down beside the drain.'],
    ['Chain house','Bridge stair','N','The counterweight goes down with a sound that carries through the bridge. The gauge case breaks the line of fire.','Climb to the road or get out below it on the grated walk.'],
    ['Flooded nave','Procession gate','W','The rose window throws a stripe across the low water. You can see the altar from between the pews.','Avoid the aisle through the gap in the washed wall. The bell stair is behind the stalls.'],
    ['Saw pit','Skidway','E','The roller bed interrupts the view under the saw. A sliver of red light marks the far end.','Get out behind the bark stacks or duck under the belt run to the boom.'],
    ['Weir controls','Clinic ramp','N','The switch desk looks over a white sheet of spray. It is hard to hear anyone in the passage behind you.','A door behind the lift goes to first aid. The chain stair turns down to the sill.'],
    ['Cooper’s shop','Street door','W','A row of casks casts a single shadow across the workshop. The rear door stands open to the water.','Take the low passage to the chandlery or step back onto the terrace.'],
    ['Winch room','Ticket ramp','E','The wheel is still spinning. A life ring hangs between the windows above the slip.','Go out by the winch or take the deck hatch beside the counter to the fender ladder.'],
    ['Packing line','Fish landing','S','The old chain goes through the wall. Waist-high tables divide the wet floor below the line of hooks.','Follow the belt into the loading bay or take the short way between the salt racks.']
  ]
}
if(typeof module!=='undefined')module.exports=Rooms
