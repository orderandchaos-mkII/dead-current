/* Branches in presentation order. The five original contracts retain their
   item, vendor, site and cash award. New text and component grants are proposals. */
'use strict'
const Campaign = (() => {
  const ranks=[0,2,5,8,12]
  const level=count=>ranks.filter(goal=>count>=goal).length
  const traders={
    M:{name:'Mara Venn',role:'Field medic',portrait:'mara',arc:'Two admissions',
      question:'Who paid for the second bed on the night of the flood?',
      chapters:['The girl on the wire','The second ward','A bed on each bank','Roll call','Night sister'],
      stock:[
        ['Water','Ration','Bandage','Patch','Trauma','Salts','Antiserum','Glowstick'],
        ['Flare','Cell'],
        ['Stim'],
        ['FlareBulb'],
        ['WardKit']
      ]},
    V:{name:'Vale',role:'Salvage mechanic',portrait:'vale',arc:'One ordinary motor',
      question:'Can the water stay down for eight minutes without taking a life?',
      chapters:['The filling','A good winding','The load test','Bypass','Plant foreman'],
      stock:[
        ['Courier','Webbing','Shell','Weave'],
        ['Lumen','FogCapsule'],
        ['Survey','TanglePad'],
        ['Visor'],
        ['Vesper']
      ]},
    I:{name:'Ion',role:'Pirate broadcaster',portrait:'ion',arc:'The minutes they took',
      question:'How did a woman stamp two time cards nineteen years apart with one blow?',
      chapters:['Double shift','A blank on the dial','The scaffold tape','The public record','Station owner'],
      stock:[
        ['KiteSpark','LumenShard','VesperRibbon','Torch'],
        ['Prism','EchoLure','Liner'],
        ['Reservoir','Glass','Hush'],
        ['Flux','Echo'],
        ['Surge']
      ]}
  }
  const offers={WardKit:{name:'Night case',contents:{Trauma:2,Antiserum:2,Stim:1},discount:15}}
  const original = {
    M1:[0,'Recording',0], V1:[1,'Sample',31], I1:[2,'BlackBox',30], M2:[3,'Idol',0], I2:[4,'Coil',30]
  }
  const jobs=[]
  function job(id,title,credits,grant,brief,returning,...legs){
    const trader=id[0],order=+id.slice(1),live=original[id]
    // Each recorded leg is banked on extraction. The next starts at home.
    const stages=legs.map(leg=>({room:leg.slice(0,2),action:leg.slice(3)}))
    const requires=live?[]:order===3&&trader!=='V'?[trader+'1',trader+'2']:[trader+(order-1)]
    jobs.push({id,trader,order,title,credits,grant,brief,returning,stages,requires,live})
  }

  job('M1','Dead air',140,{Filter:2,Brine:2},
    'My brother went off air in 1986. Last night his voice came back.',
    'Seven knocks. Then a little girl asking him to undo her belt. That’s me on the roof. Keep a thumb on the spool. Feel it pulling?',
    'K0 Recover the recording from the freight crate and deliver it sealed.')
  job('M2','Salt hymn',340,{Filter:2,Tape:1,Cloth:2},
    'They dug a choir out of the mud. Bring me the idol before it sings.',
    'Mum wrote Eli on a slip and rolled it up inside the idol. On the back she wrote Mara. That’s the side she held against her palm.',
    'S0 Take the salt idol from the reliquary and carry it home.')
  job('M3','Admit one',165,{Cloth:2,Brine:2},
    'Mum used to work casualty. She saved every scrap of carbon. Try the trolley with the broken brake.',
    'Two girls, nine years old, same name. The one in bed four had a burn right across her palm. Give me your hand. Here. As wide as that.',
    'K3 Lift the lower copy of the admissions sheet from the medical trolley.')
  job('M4','The boat lamp',190,{Filter:3,Plate:2},
    'When the road went under I ran a surgery in a cinema. Flash the old call from the shop window. Nell will know it.',
    'She sent the date in little groups of light. I had to do it on my fingers. It was the night they admitted us.',
    'K5 Set the display lamp to two long flashes and one short.',
    'S6 Take a rubbing of the reply on the ticket clerk’s slate.')
  job('M5','Left hand',215,{Shuttle:1,Tape:2},
    'The ferry children made handprints on the waiting-room wall. I put my left one up high so it’d stay dry.',
    'Her print’s on top of mine. Look where the red paint went through the bandage. That little sod got higher than me.',
    'S6 Match the two handprints above the waiting bench.',
    'S3 Hold the paper under the treatment light until the gauze pattern shows.')
  job('M6','Bed four',235,{Lamp:1,Brine:2},
    'There was a charge for a skin graft on the back of Mum’s bill. The address is a flour store.',
    'A whole ward in there. With beds for six. The Authority struck it off the books because the floor was an inch too low.',
    'K2 Copy the destination stencil on the old hospital freight.',
    'S2 Pull back the sacking over the row of bed numbers. Read the fourth.')
  job('M7','Below the line',255,{Cloth:1,Filter:2},
    'They still use that ward in a flood. I’m putting a lamp in the loft. When you try it, keep out of the window.',
    'First boat was a woman in a yellow coat with an infant tucked into it. Second one was full of beds. Somebody kept the keys.',
    'S4 Set the brass shutter on the rescue lamp to narrow.',
    'S2 Fit the shutter behind the loft grille and keep the beam on for six seconds.',
    'S6 Check the arrivals board for a chalk cross next to the ward.')
  job('M8','The burn book',275,{Braid:1,Filter:3},
    'Mum hid her nursing book in a flour tin. Take a look at the pages where the corners stick together.',
    'She dressed that hand every morning for six days. On the seventh page there’s a bill for two coach tickets. I still have one.',
    'S2 Peel the cover from the tin under the farm rack.',
    'K5 Compare both ticket numbers with the staff travel book.')
  job('M9','One fare owing',290,{Flask:1,Brine:3,Blank:1},
    'I rang the old coach company. I let it ring for an hour. A driver asked if I still wanted him to wait.',
    'His sheet says he took two children to the relay. Then someone gave him a day’s pay to drive the empty coach into the river.',
    'K5 Set the booth selector to the coach depot.',
    'K0 Listen through the dispatch call without breaking contact for eight seconds.',
    'S6 Look for the coach registration in the salvage ledger.')
  job('M10','Carbon paper',310,{Lamp:1,Tape:2},
    'All these years I thought I knew the size of Mum’s writing. I’ve been reading the top copy.',
    'She wrote hard enough to leave a mark three pages down. “If I don’t come, release them both to Eli.” That’s a discharge order.',
    'S0 Lay the order in the light under the altar lip.',
    'K3 Align the torn edge with the foot of the casualty register.')
  job('M11','Two calls for Sister',335,{Flask:1,Filter:4,Cloth:2},
    'The ward bell used to ring at North Relay. I want it back on the board, even if nobody’s down there.',
    'First call was for hot water. Second was a little girl who wanted her dress off the line before the rain got to it. I asked her what colour. She said she’d wait for Mum.',
    'S2 Close the two bed-call contacts in number order.',
    'S3 Hold the gate bypass until both white lamps catch.',
    'K0 Plug the ward into the nursing board. Let the bell finish.')
  job('M12','Next of kin',385,{Lamp:1,Flask:1,Brine:4},
    'The ward across the water needs a name on the night rota. I want them to know somebody’s coming.',
    'I put my name down twice. Once for each bed. I’ve taken the chair out of the chapel and put it by the receiver. You can sit in it if you like.',
    'K3 Recover the blank night card from the changing bench.',
    'S0 File a copy under the chapel’s empty chair or leave it sealed for the ferry nurse.',
    'S2 Hang the signed card between beds three and four.')

  job('V1','Milk teeth',240,{Vice:1,Plate:3,Tape:1},
    'Something has been growing in the cold store. I need a sample.',
    'One of the teeth had a filling. The dentist at Spindle knew the little girl by her bite. Showed me her appointment. Next Tuesday.',
    'K3 Recover the sample from the Authority vault. Bring it straight back.')
  job('V2','A motor for the bench',160,{Motor:1,Circuit:1,Shuttle:1},
    'There’s a threshing motor on blocks out at the barn. Turn it by hand. If you can feel your pulse in it, let go.',
    'Good little motor. Too small to lift a river. Just right for that dynamo of yours. Try to keep the rain off it.',
    'K4 Turn the farm bench test wheel until the white mark returns.')
  job('V3','A mouthful of lead',180,{Cable:2,Tile:2,Vice:1},
    'The dentist uses a foot drill. Never had a wire in the place. Find out where he gets the silver.',
    'Same stamp as the brushes in the cold-store motor. They’ve been melting the damn things down for fillings.',
    'K2 Take the dispatch label from the dental tin on the freight rack.')
  job('V4','Before Tuesday',210,{Plate:4,Tape:2},
    'Get the dentist a clean lot. I’m paying. And take that tin out of circulation while you’re there.',
    'He did the work a day early. Look at our sample. Smooth enamel this morning. I can still feel the hole with this hand.',
    'S5 Sort the marked bag from the clean stock under the joinery bench.',
    'K2 Swap the dental consignment at dispatch and seal the return sack.')
  job('V5','Dry windings',230,{Motor:1,Tile:1},
    'My old man kept a record of every motor they bought before the flood. One’s been sitting on a shelf for forty-one years. Find me its number.',
    'That’s our last pump motor. All copper, paper and varnish. Somebody took it down to the bunker and welded the feet to the floor.',
    'K1 Copy Daniel’s stamp from the back of the foundry ledger.',
    'K3 Check the serial through the lower inspection flap. Keep the light on for six seconds.')
  job('V6','Third bolt',255,{Rotor:1,Plate:3},
    'Three of the feet are easy. Put a spanner on the fourth and this arm of mine tries to put my fingers through my eye.',
    'Dad put the last bolt in backwards. That was his way of telling the next bloke to check what was live underneath.',
    'K6 Read the isolator sequence stamped under the pump bench.',
    'K3 Trip the isolators in that order and take the cover off the fourth foot.')
  job('V7','Copper hand',275,{Tile:2,Circuit:2},
    'There’s a child’s handprint under the frame. See if the fingers go all the way through to the works.',
    'It’s mine. They made a mould before they fitted the arm. Sixteen and I bit clean through two leather straps. I remember the foreman singing.',
    'K3 Take a wax impression of the cable gland under the motor.',
    'K1 Match the print with a casting tray by the machinist bench.',
    'S5 Run the mould through the mill’s unpowered gauge.')
  job('V8','Lift on three',300,{Die:1,Cloth:3},
    'I’ve got a trolley, a driver and twelve minutes of goodwill from the man who owns the ramp. Get that motor on the rail.',
    'She came off the truck warm. I took her apart on the pavement and there was a mouse asleep in the housing. We’re in business.',
    'K3 Hold the release until the trolley clears the stop. The ratchet carries.',
    'K2 Throw the hoist lever and sign the motor over to the pump crew.')
  job('V9','Dry run',320,{Slide:1,Motor:1,Cable:3},
    'If the drains kick back, we’ll take the windows out of every house along the canal. Start small.',
    'Needle sat dead on the line. Then the pipes went bang, bang, bang. First three notes of the tune that foreman sang.',
    'S1 Set the bleed wheel to the white witness mark.',
    'S3 Release pressure into the catch tank and record the peak.',
    'K6 Start the new pump for eight seconds on the test rail.')
  job('V10','A length of pipe',335,{Braid:1,Tile:2},
    'Take Dad’s pipe to the works. Hold it against the rail when the shift bell goes. See if you can get it to do that again.',
    'There’s a little flat on the grip. Put your thumb there and it stops. He used to take my hand and put it there when I couldn’t sleep.',
    'K1 Tap the pipe on the bell rail. Listen through the whole reply.',
    'S1 Press the flattened grip to the vibrating return pipe until it goes quiet.')
  job('V11','Last man below',360,{Rotor:1,Plate:4},
    'Someone’s got to go down to the lower switch. If I do it and this hand closes, you’ll be chiselling me off the contacts.',
    'When you opened the switch I could move two fingers I haven’t felt in twenty years. Then the hand wrote my dad’s clock number in the dust.',
    'S3 Set both floats to manual. Verify the red light goes out.',
    'S1 Throw the lower switch from behind the guard. The room goes dark.',
    'K6 Check the mechanical counter with the mains isolated.')
  job('V12','Still above water',415,{Die:1,Tile:3},
    'Eight minutes on ordinary power. The crew will keep her running between your visits. Pick a bank and keep an eye on the water.',
    'Water stayed down. Whole street went out and you could hear the kids in the flats singing through the walls. First time I’ve heard this place with the current off.',
    'K6 Lock the pump on the independent feed. Leave the crew the crank.',
    'S1 Send the spare output to the ward or to the workers’ flats.',
    'S3 Take the eight-minute trace from the gate recorder. The pen must have reached the stop.')

  job('I1','Night shift',320,{Cable:2,Tape:2},
    'The factory fired up on its own. Find out who clocked in.',
    'Sixty cards. Fifty-nine dead men and the Inspector. She clocks out in ’86 and into the precinct in 2005 on the same punch. I’d know that stamp anywhere.',
    'K1 Get the black box out of the Authority vault. Leave six slots clear.')
  job('I2','Undercurrent',225,{Circuit:2,Cable:1},
    'The pumps are picking up a signal from below. I need the old coil.',
    'I spoke today’s date through the coil. Found the answer on last week’s tape. I’ve unplugged the desk. Would you come over?',
    'S1 Recover the marked induction coil from the Authority vault and keep its tag.')
  job('I3','Blank side',175,{Blank:2,Plate:3},
    'They used the same spool for the weather and the executions. Flip it over at the ticket office. There’s room after the forecast.',
    'That’s the crowd the day they hanged me. You can hear a woman asking the man at the front if he’d mind taking his hat off.',
    'S6 Play the reverse of the ticket office reel through the end of the forecast.')
  job('I4','House lights',205,{Circuit:2,Brine:2},
    'I used to make this whole block dance with one record. I need to know which windows can still hear me.',
    'Count the flashes. There’s one too many. The last answer came from the empty space where the telephone exchange used to be.',
    'K5 Switch on the window sets in pairs. Leave the last one dark.',
    'K0 Record the eighth reply at the electrical bench.')
  job('I5','Missing bars',225,{Coil:1,Blank:2},
    'The last reply has half a song in it. The drummer dropped a stick on the club pressing. Listen for it hitting the floor.',
    'There. Just before the bridge. Now listen to the factory clock. Every time she punches out we lose the same eight bars.',
    'S4 Play the club pressing on the cabin set. Mark the dropped stick.',
    'K1 Cue the time clock against the record and catch the missing passage.')
  job('I6','Pay envelope',245,{Quartz:1,Circuit:1},
    'Those men drew a pension until 2005. Ask a filing clerk where you send money when the whole family’s drowned.',
    'Fifty-nine money orders to the same empty room. Somebody paid the rent on a telephone for nineteen years.',
    'S5 Lift the carbon roll in the mill filing cabinet.',
    'K2 Compare the account number with the bonded freight receipts.')
  job('I7','Open channel',270,{Slide:1,Cable:3,Plate:2},
    'I’m going to read those names again. I’d like to give them a chance to answer this time. Patch me through.',
    'A man asked me to tell his wife he’d be on the late boat. He’s standing under the factory clock. He can see the Inspector putting on her coat.',
    'S1 Set the recorder to return. Leave the gain below the red band.',
    'S6 Bridge the two brass terminals at the ticket desk.',
    'K1 Hold the talk key open for seven seconds. Everyone near the clock can hear it.')
  job('I8','Witness number sixty',295,{Quartz:1,Blank:2},
    'We’ve got a live witness at Spindle. We need a picture. The precinct photographer kept the bad exposures for blackmail.',
    'She steps out of the lift in a summer dress and a blue uniform coat. The sleeve is on fire. Someone’s put a wet towel round her hand.',
    'K5 Hold the contact sheet against the booth light.',
    'K3 Develop the frame under the trolley hood. Keep the shutter closed until the lamp dies.')
  job('I9','Wet rope',305,{Circuit:3,Tape:3},
    'There’s a minute missing from the scaffold tape. If you find my voice anywhere in there, let it run.',
    'That kid reading the warrant can barely get the words out. Somebody in the queue behind him is helping. Turn it up. That’s my voice.',
    'S0 Restore the chapel deck to quarter speed.',
    'S6 Set the playback head to the outer track.',
    'K0 Let the scaffold minute pass through the fast spool. Retrieve the splice.')
  job('I10','The relief man',340,{Rotor:1,Blank:2},
    'Look on the back of her card. There’s a space for the one who took her place. Pencil will bring it up.',
    'It says RELIEF TO FOLLOW. They used to make the last man stay down till the next one came on. He’s still waiting under that clock.',
    'K1 Take a rubbing from the back of the Inspector’s card.',
    'S5 Verify the relief stamp against the punch at the mill.')
  job('I11','All stations',360,{Quartz:1,Cable:2},
    'If I put the factory out on the emergency band, they’ll cut me off at the first name. I want three transmitters and a head start.',
    'They took us off the air in six seconds. A second later the whole marsh came up on the chorus. Every radio in the district knows that song.',
    'S4 Aim the cabin aerial downriver and lock it.',
    'S1 Key the drain transmitter. Keep the carrier up through the warning tone.',
    'K5 Turn the shop display up to full volume. Keep the set running for six seconds.')
  job('I12','The unbroken side',430,{Die:1,Blank:3},
    'We’ve got the whole shift on one tape. No cuts. Pick a side of the river to hear it first. Then pull the red lead.',
    'Fifty-nine men walked up to that microphone and gave their names. The last one stayed to say goodnight. In the flat above me a woman moved a chair right up to the radio.',
    'S6 Send the master to the ferry families or to the workers’ flats first.',
    'K1 Put the uncut recording on the public address line.',
    'K0 Pull the red monitor lead after the last name. Leave the outgoing phone alone.')

  // Additional objective rules. A borrowed instrument is scoped to a raid.
  // "Wear" and "inspect" never consume the checked equipment.
  const checks={
    M3:[['bring','Torch','Optional','A lamp exposes the lower impression. Using the treatment light takes six extra seconds.']],
    M5:[['leave','Bandage','1 extracted','Leave a clean dressing in the sluice tray. The gauze makes the second print visible.']],
    M6:[['wear','Shell','Either helmet','Enter the ward in a Shell or Sentinel. The warden also accepts the stamped loan hood.']],
    M7:[['leave','Glowstick','2 from any source','Fit two sticks behind the lamp as emergency markers.']],
    M9:[['bring','LastFare','Optional','Show a chit to read the coach list at the outer hatch. Keep the chit.']],
    M10:[['inspect','Trauma','1 unopened','The gauze in a complete kit carries the ward mark. Show the kit and take it back.']],
    M11:[['leave','Cable','1 extracted','Bridge the bed-call contacts with a length of recovered cable.']],
    M12:[['leave','Sterile','1 pack or 2 patches','Stock the bed. Hand-made supplies count.']],
    V3:[['leave','Plate','2 extracted','Set the two strips aside for a brush comparison.']],
    V4:[['inspect','Snips','1 tool or bench pair','Use the snips on the sealed bag. A blunt pair hangs by the saw.']],
    V5:[['bring','Torch','1 light','A hand lamp, a mounted torch or Vale’s loan light works.']],
    V6:[['inspect','Weave','Below 50% or a torn sample','Show Vale a chest panel from a failed vest. A scrap from the bunker guard post also carries the burn.']],
    V7:[['inspect','Gauge','Loan gauge','Match the casting with Vale’s gauge or the one in the mill.']],
    V8:[['leave','Loom','1 loom or cable and tape','Tie the trolley brake to the hoist. Only the materials stay.']],
    V9:[['wear','Lumen','Fitted long arm','Route the diagnostics through a Lumen with a Prism and torch, or the test frame beside the pump. Return the frame to the cradle.']],
    V10:[['bring','StampKey','Optional','A marked key opens the service grille. Otherwise ring the bell. No tab is spent here.']],
    V11:[['wear','Webbing','1 rig or Survey','Cross the inspection rail with either carrier. Keep the whole loadout.']],
    V12:[['inspect','Motor','1 extracted or installed','Show a motor’s original serial or photograph the one on your generator.']],
    I3:[['inspect','Cassette','1 tape or office reel','Cue the reverse track. Keep any tape you brought.']],
    I4:[['leave','Circuit','1 extracted','Leave a working circuit in the set by the door.']],
    I5:[['wear','Torch','Mounted or hand-held','Read the grooves by a low beam. Use the booth lamp if needed.']],
    I6:[['bring','LastFare','Optional','Show the clerk a ferry chit to secure the account copy in silence.']],
    I7:[['leave','Cable','1 from any source','Replace the jumper at the desk.']],
    I8:[['inspect','Prism','Prism or Oracle','Use one fitted optic to enlarge the photograph. A fixed magnifier is slower.']],
    I9:[['inspect','Hush','Optional comparison','Feed the suppressor test tone through the head. The open track takes longer and draws attention.']],
    I10:[['leave','Tape','2 extracted','Lift the reverse stamp on two strips.']],
    I11:[['leave','EchoLure','1 lure or 1 cassette','Leave a loop at the shop until the emergency band takes it.']],
    I12:[['wear','Webbing','Rig or empty sling','Clip the recorder to a rig or clear a long-arm mount. Return it with the recording.']]
  }
  // Count a concrete route through each irreversible deposit. The second
  // number is a one-based leg. Alternatives remain in the authored checks.
  // "issued" models items bought out of the ordinary field kit allowance.
  const deposits={
    M5:[2,{Bandage:1},'extracted'], M7:[2,{Glowstick:2},'issued'],
    M11:[1,{Cable:1},'extracted'], M12:[3,{Patch:2},'issued'],
    V3:[1,{Plate:2},'extracted'], V8:[1,{Cable:1,Tape:1},'any'],
    I4:[1,{Circuit:1},'extracted'], I7:[2,{Cable:1},'any'],
    I10:[1,{Tape:2},'extracted'], I11:[3,{EchoLure:1},'issued']
  }
  for(const j of jobs){
    if(deposits[j.id]){
      const [leg,cost,source]=deposits[j.id]
      j.stages[leg-1].deposit={cost,source}
    }
    j.checks=(checks[j.id]||[]).map(([verb,item,amount,rule])=>({verb,item,amount,rule}))
    if(j.live)j.checks.unshift({verb:'deliver',item:j.live[1],amount:'1 marked copy',rule:'Secure the contract copy on extraction and hand it in once.'})
  }
  const coda={
    title:'One minute left',requires:Object.keys(original),
    text:'The five recordings share a hum. Ion lines them up and opens the outgoing side of the call to 17 November 1986. The voice is Eli’s. The breath is yours. The receiver stays on the hook for the next chapter.'
  }
  return {ranks,level,traders,offers,original,jobs,coda}
})()
if (typeof module!=='undefined') module.exports = Campaign
