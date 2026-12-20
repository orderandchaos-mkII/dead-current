//! Final, metre-space fit of wall runs, after the street and lot passes.
//! Place immovable strokes first. A generated panel must either end at a legal
//! socket or leave a genuine passage, measured to the outside of its posts.
use crate::catalogue::wall_spec;
use crate::footprint::*;
use crate::spatial_sdf::SpatialLedger;
use crate::urban_wfc::{is_manual_wall, AutoWall, DoorPath};
use crate::wfc_solver::SolvedBuilding;
use glam::{vec2, Vec2};

fn gate(w:&AutoWall)->bool {wall_spec(&w.wall_type).is_gate}
fn fixed(w:&AutoWall)->bool {is_manual_wall(&w.source_uid)}
fn set(w:&mut AutoWall,l:Line) {
    [w.ax,w.az]=l.a.to_array();
    [w.bx,w.bz]=l.b.to_array();
}
fn set_end(w:&mut AutoWall,end:usize,p:Vec2){
    if end==0 {[w.ax,w.az]=p.to_array()} else {[w.bx,w.bz]=p.to_array()}
}
fn path(p:&DoorPath)->Line{Line::new(vec2(p.ax,p.az),vec2(p.bx,p.bz))}

/// A garden gate drawn down the centre of a plot is often half a bay away
/// from the actual back door. Slide the posts and the two *matching* rails
/// together. Never move a pinned stroke or push a post into the next plot.
pub fn align_paths(raw:&mut [AutoWall],paths:&[DoorPath]) {
    for i in 0..raw.len() {
        if fixed(&raw[i]) || raw[i].wall_type!="garden_gate" {continue}
        let l=Line::wall(&raw[i]);
        let d=l.dir();
        let side=|sign:f32| {
            let mut found=None;
            for (j,w) in raw.iter().enumerate() {
                if gate(w) || fixed(w) {continue}
                let o=Line::wall(w);
                if o.dir().dot(d).abs()<0.96 {continue}
                for end in 0..=1{
                    let a=o.at_end(end);
                    if a.distance(l.mid()+d*sign*l.len()*0.5)<0.08 && (o.at_end(1-end)-a).dot(d)*sign>0. {
                        found=Some((j,end,o.at_end(1-end)));
                    }
                }
            }
            found
        };
        let (Some(left),Some(right))=(side(-1.),side(1.)) else {continue};
        let full=Line::new(left.2,right.2);
        let Some(aim)=paths.iter().filter_map(|p|full.intersects(path(p))).filter(|p|p.distance(l.mid())<2.1)
            .min_by(|a,b|a.distance(l.mid()).total_cmp(&b.distance(l.mid()))) else {continue};
        if full.len()<l.len()+0.6 {continue}
        let dir=full.dir();
        let hw=(l.len()*0.5).max(1.19);
        if full.len()<2.*hw+0.12 {continue}
        let x=(aim-full.a).dot(dir).clamp(hw+0.06,full.len()-hw-0.06);
        let mut a=full.a+dir*(x-hw);
        let mut b=full.a+dir*(x+hw);
        // Avoid an extra miniature panel between a post and a party fence.
        if a.distance(full.a)<0.62 {a=full.a}
        if b.distance(full.b)<0.62 {b=full.b}
        set_end(&mut raw[left.0],left.1,a);
        set_end(&mut raw[right.0],right.1,b);
        set(&mut raw[i],Line::new(a,b));
    }
}

fn attached(a:Line,b:Line)->bool{
    a.distance(b.a).min(a.distance(b.b)).min(b.distance(a.a)).min(b.distance(a.b))<=SEAM
}

// Intersection of a finite line against an expanded oriented rectangle.
// Enlarge by the support radius of the actual panel, including the end caps.
fn forbidden(l:Line, half:Vec2, rect:Rect, gap:f32)->Option<(f32,f32)> {
    let start=rect.to_local(l.a);
    let d=l.dir();
    let dir=vec2(rect.side.dot(d),rect.front.dot(d));
    let sz=rect.half+dir.abs()*half.y+dir.perp().abs()*half.x+Vec2::splat(gap);
    let (mut lo,mut hi)=(0f32,l.len());
    for axis in 0..2 {
        if dir[axis].abs()<1e-6 {
            if start[axis].abs()>sz[axis]{return None}
        }else{
            let a=(-sz[axis]-start[axis])/dir[axis];
            let b=(sz[axis]-start[axis])/dir[axis];
            lo=lo.max(a.min(b));
            hi=hi.min(a.max(b));
        }
    }
    (hi>lo).then_some((lo,hi))
}

struct Fit<'a> {
    bodies:Vec<Footprint>,
    protected: Vec<Rect>,
    ledger:&'a SpatialLedger,
}
impl Fit<'_> {
    fn rejects(&self,r:Rect,l:Line)->bool {
        self.protected.iter().any(|p|r.overlaps(*p,0.))
            || self.bodies.iter().any(|b|b.outer.near(r,MIN_GAP) && b.gap(r)<MIN_GAP && !b.joined(l))
    }
    fn on_street(&self,p:Vec2)->bool {
        self.ledger.in_vehicular_road(p.x,p.y,0.01,false)
            || self.ledger.in_water_or_quay(p.x,p.y,0.15)
            || self.ledger.in_pavement_path(p.x,p.y,-0.22)
    }
    /// Project the far end onto an occupied facade. For a corner or a broken
    /// row, clamp to the nearest jamb and test the angle again after clamping.
    fn square(&self,l:Line)->Line {
        let mut best=l;
        let mut score=f32::INFINITY;
        for b in &self.bodies{
            if b.outer.point_gap(l.a)>2.05 {continue}
            for f in &b.faces{
                if f.party || f.normal.dot(l.dir())<0.78 || f.line.distance(l.a)>2.05{continue}
                let p=f.line.closest(l.b);
                let candidate=Line::new(p,l.b);
                let dist=p.distance(l.a);
                if dist>2.15 || candidate.len()<0.53 || !f.fits(p,candidate.dir()) {continue}
                let cost=dist+10.*(1.-candidate.dir().dot(f.normal));
                if cost<score && b.joined(candidate) && !self.on_street(p)
                   && !self.protected.iter().any(|r|r.point_gap(p)<0.15){
                    best=candidate;
                    score=cost;
                }
            }
        }
        best
    }
    fn clip(&self,w:&AutoWall,placed:&[AutoWall])->Vec<Line>{
        let l=Line::wall(w);
        let r=wall_rect(w);
        let half=vec2(r.half.x,r.half.y-l.len()*0.5);
        let mut forbidden_spans=Vec::new();
        let mut cuts=Vec::new();
        let mut remove=|ob:Rect,min:f32,ideal:f32|{
            if r.near(ob,min) && r.gap(ob)<min {
                let mut interval=forbidden(l,half,ob,ideal+0.005);
                // A compact yard can still take a two-player path.
                if interval.is_some_and(|(a,b)|a.max(l.len()-b)<1.5){
                    interval=forbidden(l,half,ob,min+0.005);
                }
                if let Some(v)=interval{forbidden_spans.push(v);}
            }
        };
        for b in &self.bodies {
            if !b.outer.near(r,MIN_GAP) || b.joined(l){continue}
            for &ob in &b.solids{remove(ob,MIN_GAP,PREFERRED_GAP)}
        }
        for &ob in &self.protected {remove(ob,0.03,0.04)}
        for other in placed {
            let o=Line::wall(other);
            let ob=wall_rect(other);
            if !r.near(ob,MIN_GAP){continue}
            if l.dir().dot(o.dir()).abs()>0.975 {
                let x=(o.a-l.a).dot(l.dir());
                let y=(o.b-l.a).dot(l.dir());
                if x.max(y).min(l.len())-x.min(y).max(0.)>0.1{
                    remove(ob,MIN_GAP,PREFERRED_GAP);
                    continue
                }
            }
            if attached(l,o){continue}
            if let Some(p)=l.intersects(o) {
                let t=p.distance(l.a);
                if t>0.45 && t<l.len()-0.45{
                    cuts.push((t,t));
                    continue
                }
            }
            remove(ob,MIN_GAP,PREFERRED_GAP);
        }
        forbidden_spans.extend(cuts);
        forbidden_spans.sort_by(|a,b|a.0.total_cmp(&b.0));
        let mut cursor=0.;
        let mut segments=Vec::new();
        for (a,b) in forbidden_spans.into_iter().chain([(l.len(),l.len())]) {
            // Oblique cuts through the corner of a keep-out can be much
            // narrower than the keep-out itself. Widen such cuts at the jambs.
            let extra=if a<b { ((PREFERRED_GAP+half.y*2.-(b-a))*0.5).max(0.) } else {0.};
            let (a,b)=(a-extra,b+extra);
            if a-cursor>0.45 {
                let piece=Line::new(l.a+l.dir()*cursor,l.a+l.dir()*a);
                let mut test=w.clone();
                set(&mut test,piece);
                let rr=wall_rect(&test);
                // A second trim can turn a previously attached run into a
                // detached stub. Never let a final cut introduce a new pinch.
                if !self.rejects(rr,piece) && !placed.iter().any(|v|{
                    let q=wall_rect(v);
                    rr.near(q,MIN_GAP) && !attached(piece,Line::wall(v)) && rr.gap(q)<MIN_GAP-0.0001
                }) {
                    segments.push(piece)
                }
            }
            cursor=b.max(cursor);
        }
        segments
    }
}

fn fit_end(l:Line,gates:&[AutoWall],placed:&[AutoWall],fit:&Fit<'_>)->Line{
    let square=fit.square(l);
    if fit.bodies.iter().any(|b|b.outer.point_gap(square.a)<=SEAM && b.joined(square)){return square}
    let mut target=None;
    let mut cost=f32::INFINITY;
    for w in gates.iter().chain(placed) {
        let o=Line::wall(w);
        let p=o.closest(l.a);
        if p.distance(l.a)>1.8{continue}
        let candidates=if gate(w) {[o.a,o.b,o.a]} else {[o.a,o.b,p]};
        for (j,q) in candidates.into_iter().enumerate() {
            let dist=l.a.distance(q);
            let new=Line::new(q,l.b);
            let direction=l.dir().dot(new.dir());
            if dist>1.8 || new.len()<0.45 || direction<0.974 || (dist>0.12 && fit.on_street(q)) {continue}
            if gate(w) && (q-o.mid()).dot(new.dir())< -0.01 {continue}
            let bend=1.-direction;
            let score=dist+bend*12.+if gate(w){-0.35}else if j==2{0.22}else{0.};
            if score < cost {
                target=Some(new);
                cost=score;
            }
        }
    }
    target.unwrap_or(l)
}

fn anchored(p:Vec2,solid:&[AutoWall],bodies:&[Footprint])->bool{
    solid.iter().any(|w|!gate(w) && Line::wall(w).distance(p)<=SEAM) || bodies.iter().any(|b|b.contains(p,SEAM))
}

pub fn fit_walls(walls:Vec<AutoWall>, buildings:&[SolvedBuilding], ledger:&SpatialLedger, paths:&[DoorPath])->Vec<AutoWall>{
    let bodies=Footprint::all(buildings);
    let protected=bodies.iter().flat_map(|b|b.entrances.iter().copied())
        .chain(paths.iter().map(|p|path(p).rect(p.width*0.5))).collect();
    let fit=Fit{bodies,protected,ledger};
    let mut solved=Vec::new();
    let mut panels=Vec::new();
    let mut gates=Vec::new();
    for w in walls {
        if gate(&w) {
            if fixed(&w) || gate_opening(&w).half.y*2.>=MIN_GAP {
                gates.push(w);
            }
        } else if fixed(&w) {
            solved.push(w);
        } else {
            panels.push(w)
        }
    }
    // Stable ordering makes the same seed resolve the same way, even when
    // a hand-drawn line is promoted from the procedural layer.
    panels.sort_by(|x,y|{
        let priority=|w:&AutoWall|(w.source_uid.is_some(),w.kind!="courtyard");
        priority(y).cmp(&priority(x)).then_with(||Line::wall(y).len().total_cmp(&Line::wall(x).len()))
    });
    for mut w in panels {
        let a=fit_end(Line::wall(&w),&gates,&solved,&fit);
        let b=fit_end(a.reversed(),&gates,&solved,&fit).reversed();
        set(&mut w,b);
        for line in fit.clip(&w,&solved){
            let mut piece=w.clone();
            set(&mut piece,line);
            solved.push(piece);
        }
    }
    for mut w in gates {
        if !fixed(&w) {
            // Weld to the *final* rails, after all splits. Never stretch a
            // gate into an orphaned opening, or hang a leaf across a door.
            for end in 0..2 {
                let l=Line::wall(&w);
                let p=l.at_end(end);
                if anchored(p,&solved,&fit.bodies){continue}
                if let Some(q)=solved.iter().filter(|s|!gate(s)).map(|s|Line::wall(s).closest(p))
                    .filter(|q|p.distance(*q)<0.65).min_by(|x,y|p.distance(*x).total_cmp(&p.distance(*y))){
                    set_end(&mut w,end,q);
                }
            }
            let l=Line::wall(&w);
            if ![l.a,l.b].iter().all(|&p|anchored(p,&solved,&fit.bodies)) {continue}
            let mut opening=gate_opening(&w);
            let r=wall_rect(&w);
            if opening.half.y*2.<MIN_GAP || fit.bodies.iter().any(|b|{
                (b.outer.near(r,MIN_GAP) && b.gap(r)<MIN_GAP && !b.joined(l))
                  || b.entrances.iter().any(|e|e.overlaps(r,0.))
            }) || solved.iter().any(|s|gate(s) && r.overlaps(wall_rect(s),0.05)) {continue}
            let leaf_clear=|candidate:&AutoWall|{
                gate_parts(candidate).iter().enumerate().all(|(i,part)|{
                    !fit.protected.iter().any(|q|part.overlaps(*q, -0.01))
                    && !fit.bodies.iter().any(|b|b.outer.near(*part,0.) && b.gap(*part)< -0.02 && !b.joined(l))
                    && (i<2 || !solved.iter().any(|s|{
                        // Intersecting the hinge is intentional. Penetrating
                        // the panel beyond the hinge is not.
                        let away=if candidate.wall_type=="yard_gate"{*part}else{
                            let inset=(part.half.y*0.6).min(0.22);
                            Rect::aligned(part.c+part.front*inset,part.front,part.half-vec2(0.,inset))
                        };
                        wall_rect(s).overlaps(away,-0.01) || (wall_rect(s).overlaps(*part,-0.01) &&
                            Line::wall(s).distance(part.c)<part.half.y*0.7)
                    }))
                })
            };
            if !leaf_clear(&w) {
                set(&mut w,l.reversed());
                opening=gate_opening(&w);
                if !leaf_clear(&w){continue}
            }
            let centre=Rect::aligned(opening.c,opening.front,vec2(1.32,MIN_GAP*0.5));
            if solved.iter().any(|s|centre.overlaps(wall_rect(s),0.)) {continue}
        }
        solved.push(w);
    }
    // Remove short loose offcuts. Retain even very short jambs when they
    // provide the physical connection between a post and a return wall.
    let mut keep=vec![true;solved.len()];
    for (i,w) in solved.iter().enumerate(){
        let l=Line::wall(w);
        if fixed(w) || gate(w) || l.len()>=2.15 {continue}
        keep[i]=[l.a,l.b].iter().any(|&p|{
            fit.bodies.iter().any(|b|b.contains(p,SEAM)) ||
            solved.iter().enumerate().any(|(j,q)|i!=j && Line::wall(q).distance(p)<=SEAM)
        });
    }
    solved.into_iter().zip(keep).filter_map(|(w,k)|k.then_some(w)).collect()
}
