#include "archive.hpp"
#include "field-guide.hpp"
#include "app.hpp"
#include <fstream>
#include <sstream>
#include <zlib.h>

namespace dc {
namespace folio {
namespace {
struct Directory {
    string file;
    array<uint32_t, slots + 1> offset{};

    explicit Directory(const string &path) : file(path) {
        std::ifstream in(path, std::ios::binary | std::ios::ate);
        auto size = in.tellg();
        array<uint8_t, header> data{};
        if (size < header || !in.seekg(0) || !in.read(reinterpret_cast<char *>(data.data()), data.size()) ||
            std::memcmp(data.data(), "DCF6", 4))
            return;
        array<uint32_t, slots + 1> offsets{header};
        for (int i = 0; i < slots; ++i) {
            auto &end = offsets[i + 1];
            for (int j = 0; j < 4; ++j)
                end |= uint32_t(data[4 + i * 4 + j]) << (8 * j);
            if (end < offsets[i] || end - offsets[i] > compressBound(bytes(group(i))))
                return;
        }
        if (size == std::streamoff(offsets.back()))
            offset = offsets;
    }
};

// Only the small offset table stays in RAM after a page turn.
const auto &directory(const string &path) {
    static Directory current(path);
    if (current.file != path)
        current = Directory(path);
    return current.offset;
}
} // namespace

bool available(const string &path, int id, int view) {
    if (path.empty() || id<0 || view<0 || view>paper || id>=entries(view) ||
        ((view==study || view==formHead) && !id) || (view==2 && id>=3))
        return false;
    const auto &offset = directory(path);
    int i = slot(id,view);
    return offset[i] < offset[i + 1];
}

bool read(const string &path, int id, int view, vector<uint8_t> &rgb) {
    rgb.clear();
    if (!available(path, id, view))
        return false;
    const auto &offset = directory(path);
    int i = slot(id,view);
    vector<uint8_t> packed(offset[i + 1] - offset[i]), indexed(bytes(view));
    std::ifstream in(path, std::ios::binary);
    uLongf n = indexed.size();
    if (!in.seekg(offset[i]) || !in.read(reinterpret_cast<char *>(packed.data()), packed.size()) ||
        uncompress(indexed.data(), &n, packed.data(), packed.size()) != Z_OK || n != indexed.size())
        return false;
    rgb.resize(3 * (n - palette));
    for (size_t p = palette; p < n; ++p)
        std::memcpy(rgb.data() + (p - palette) * 3, indexed.data() + indexed[p] * 3, 3);
    return true;
}
} // namespace folio

bool Ui::plate(int id, int view, float x, float y, float width, float height) {
    if (!atlas || width <= 0 || height <= 0 || !folio::available(platePath, id, view))
        return false;
    int index = folio::slot(id,view);
    int sourceW = folio::width, sourceH = folio::height(view);
    if (plateIndex == -2 - index)
        return false;
    if (plateIndex != index) {
        vector<uint8_t> rgb;
        if (!folio::read(platePath, id, view, rgb)) {
            plateIndex = -2 - index;
            return false;
        }
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, atlas);
#ifdef DC_OFFSCREEN
        // The GLES test renderer requires an exact match to the RGBA atlas.
        vector<uint8_t> rgba(sourceW * sourceH * 4, 255);
        for (int p = 0; p < sourceW * sourceH; ++p)
            std::memcpy(rgba.data() + 4 * p, rgb.data() + 3 * p, 3);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, folioTop, sourceW, sourceH, GL_RGBA, GL_UNSIGNED_BYTE,
                        rgba.data());
#else
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, folioTop, sourceW, sourceH, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
#endif
        glGenerateMipmap(GL_TEXTURE_2D);
        plateIndex = index;
    }
    // Keep sample centres inside the print, away from the neighbouring portraits.
    quad(x, y, width, height, {1, 1, 1}, 1, .5f / 1024, (folioTop+.5f) / 1024, (sourceW - 1) / 1024.f,
         (sourceH - 1) / 1024.f);
    return true;
}

namespace {
struct File {
    const char *name, *role, *status, *place, *note;
};
constexpr File files[] = {
    {"Mara", "Field medic", "CONTACT", "North relay",
     "Mara still keeps her brother's name on the night rota. He went off air in "
     "1986. Last night the receiver in her surgery picked up his voice."},
    {"Vale", "Salvage mechanic", "CONTACT", "Cold bunker",
     "Vale can tell a dead motor by the smell. Something in the cold store has been "
     "growing on the copper. He brought me a tooth in a matchbox."},
    {"Ion", "Pirate radio dealer", "CONTACT", "Spindle works",
     "The Flood Authority hanged Ion for pirate broadcasting in '09. At midnight he read the "
     "names of the men who'd done it. He's opened every show with them since."},
    {"Wire Runner", "Playable raider   /   Courier", "SIGHTING", "Kestrel",
     "They carry letters between the dry floors. A pink wax seal means the sender "
     "has paid for a reply. A black one means there is nobody left to write to."},
    {"Flood Warden", "Flood Authority", "SIGHTING", "North floodplain",
     "The old municipal coat still has its brass tram buttons. The man inside has no "
     "name on the roll. Each morning somebody signs for his breakfast."},
    {"Lamplighter", "Playable raider   /   Electrician", "SIGHTING", "Exchange",
     "She can empty a locker in seconds. She keeps one work light burning over the old "
     "telephone booth. The coins in the return tray are always warm."},
    {"Mire Runner", "Playable raider   /   Forager", "SIGHTING", "Red sluice",
     "The yellow coat took one thing from each bag all the way to the sluice. "
     "When I doubled back, I met it coming the other way."},
    {"Switchback", "Playable raider   /   Climber", "SIGHTING", "Pine lodge",
     "When the rain cuts off the ridge, people tie bells to the rope outside the "
     "lodge. By dawn the rope is dry and the bells have gone."},
    {"Linekeeper", "Playable raider   /   Tram worker", "SIGHTING", "Dredge road",
     "She changes the points at four each morning. The tracks have been under water "
     "for years. You can still see the sparks go by."},
    {"The Choir", "Relay apparition", "CONFIRMED", "Relay 09",
     "Seven faces, eyes shut. I thought they were asleep. "
     "I could feel the first note in my fillings. Then I heard the others running."},
    {"The Undertide", "Water breach", "CONFIRMED", "Flood channels",
     "Watch for green eyes under the surface. Running through water can wake the Undertide. "
     "The first rings close on the splash. The next ones can find you on the bank."},
    {"The Listener", "Signal mimic", "CONFIRMED", "Ferry shed",
     "A public address horn grows through the collar of a patrol coat. The shed log "
     "records the call sign of a missing launch coming from the horn."},
    {"Relay Hart", "Forest apparition", "CONFIRMED", "Pine lodge",
     "A stag with aerials growing along both antlers. A ranger reported the 1986 "
     "flood warning drowning out the rescue channel as it passed."},
    {"Lost Property Man", "Porter", "CONFIRMED", "Exchange",
     "On the last reel a satchel blinks. The platform buckles. By the time "
     "the porter stands up, the top case is three metres off the ground."},
    {"Night Bell", "Marsh pilgrim", "CONFIRMED", "Tide chapel",
     "A bronze shell on jointed legs follows the old church path. An upside-down "
     "face swings below the rim. Boatmen say the eyes turn before the bell does."},
    {"The Hollow", "Echoing predator", "CONFIRMED", "Spindle works",
     "Six legs, a ring of eyes and a clear view through the teeth. The Watch knows "
     "four forms by ear. Rasp, Venin, Halo and Canker each give a different warning."},
    {"Transformer Moth", "Grid apparition", "CONFIRMED", "Drain works",
     "Scorch marks span three cabinets. The electrician found scales inside the bulbs. "
     "Each reported sighting coincides with a local blackout."},
    {"Toll Collector", "Station ghost", "CONFIRMED", "Reed ferry",
     "A peaked cap hangs above an empty collar. Two passengers had holes punched "
     "through their papers. The Watch refused both of them passage."},
    {"Night Operator", "Returned call", "CONFIRMED", "North relay",
     "The sets in the shop window show one face at twelve different ages. A dial tone "
     "comes from his chest. His right hand still holds the other end of the line."},
    {"The Negative", "Light hunter", "CONFIRMED", "Bonded store",
     "Survey crews found their own shadows burnt into the wall. The plates in the "
     "camera were blank. Under a lens every grain had split in two."},
    {"Kiln Ox", "Blood tracker", "CONFIRMED", "Spindle works",
     "The furnaces came back on during the evacuation. Three short stacks pushed "
     "through the roof of number four before the foreman could cut the power."},
    {"Canal Constable", "Flood Authority", "SIGHTING", "Canal precinct",
     "The beat runs from the towpath to the old signal box. Each time the water "
     "rises, the constables paint the boundary one floor higher."},
    {"Inspector", "Precinct command", "RUMOUR", "Canal precinct",
     "She carries the eviction register in a waterproof sleeve. Some of the "
     "addresses are at the bottom of the canal."},
    {"Bulkhead Breaker", "Flood Authority", "RUMOUR", "Bonded store",
     "The dockyard sold its last hulls by the sheet. Now you can still read the "
     "names of the ships across the shoulders of the night patrol."},
    {"Signalman", "Precinct radio", "RUMOUR", "Drain works",
     "He relays the roll call from the sluice. I heard my own name twice last "
     "winter. The second time somebody answered."},
    {"Marsh Patrol", "Flood Authority", "SIGHTING", "Red sluice",
     "The marsh units took over the old fire station. Their launch leaves at dusk "
     "with its lamps on. The same lamps are burning under the pier at dawn."},
    {"Tally Clerk", "Confiscation office", "RUMOUR", "Bonded store",
     "The clerk weighs every parcel twice. The difference goes in a little red book "
     "under the heading 'Things still inside'."},
    {"Nell Okoro", "Trader   /   Reed Ferry Mutual", "COMING SOON", "Reed ferry",
     "Nell broke the siege with a school boat and a book of half fares. The Authority wants "
     "her passenger list. So do the families on the other bank."},
    {"Hesh Tan", "Trader   /   Spindle Cooperative", "COMING SOON", "Spindle works",
     "He built the first clock that could measure a tear. Each repair takes a minute off "
     "his watch. He's saving the last one for a woman who missed her train."},
    {"Sister Sable", "Trader   /   Second Voice", "COMING SOON", "Tide chapel",
     "Sable calls the Horrors the Throughborn. At Tide Chapel she takes a wedding ring "
     "and two names in exchange for one voice on the wire."},
    {"Orrin Bell", "Commander   /   Dry Floors", "COMING SOON", "Canal precinct",
     "Orrin used to carry people out of burning flats. When the Authority raised the rent, "
     "he took the stairwells. He still has a key to every front door."},
    {"Rue", "Raider   /   Black Wax", "COMING SOON", "Exchange",
     "An undelivered letter saved Rue's life. Now she opens every black seal and sells "
     "the warning twice. A runner on her old route wants the originals."},
};
static_assert(std::size(files) == folio::count);
constexpr int groups[] = {0, 3, 9, folio::authority, folio::preview, folio::count};
constexpr const char *labels[] = {"TRADERS", "FLOODPLAIN", "HORRORS", "AUTHORITY", "COMING SOON"};
static_assert(std::size(groups)==std::size(labels)+1);
int groupOf(int id) {
    return int(std::upper_bound(std::begin(groups), std::end(groups), id) - groups) - 1;
}
string serial(int i) {
    return (i < 9 ? "0" : "") + std::to_string(i + 1);
}
bool motionAvailable(const App &app, int id) {
    return folio::creature(id) || (app.scene.motions.available() && MotionBank::outfit(id)>=0);
}
constexpr int hollowFile=15, tapeOwner=-2;
constexpr struct Recording {
    const char *name, *place, *note;
    Color tint;
} recordings[]={
    {"Rasp","Spindle works","Red eyes and a dragging foot. A fast rattle of teeth precedes "
      "a straight rush. A closed door can buy you time.",{1,.29f,.44f}},
    {"Venin","Cold bunker","Two green sacs fill in turns. The hiss breaks into little spits "
      "before it strikes. Antiserum clears the venom.",{.73f,.94f,.29f}},
    {"Halo","Drain works","A violet loop rises above the eyes. The note climbs as it charges. "
      "A direct hit can leave you too winded to run.",{1,.44f,.93f}},
    {"Canker","Red sluice","A heavy throat below the teeth. Three swallows precede the spray. "
      "The splash hurts and the pool slows you down.",{1,.88f,.58f}}
};
static_assert(std::size(recordings)==std::size(tellTicks));
static_assert(int(Sound::BreathCanker)-int(Sound::BreathRasp)==Canker);
bool hollowReel(const App &app) {
    return app.archiveId==hollowFile && app.archiveView==2;
}
bool soundStudy(const App &app) {
    return app.archiveView==2 && (app.archiveId==hollowFile || folio::creature(app.archiveId));
}
const vector<float> &recording(const App &app,int track) {
    const auto &m=app.audio.mixer;
    if(hollowReel(app))
        return m.bank[int(track ? Sound::RushTell : Sound::BreathRasp)+app.archiveForm];
    if(app.archiveId==9 || app.archiveId==10) {
        const int index=app.archiveId==9 ? (track?foley::chorus:foley::sob)
                                        : (track?foley::breach:foley::tide);
        return m.originals->clips[index][0];
    }
    int i=visitorIndex(app.archiveId);
    if(i<0)return m.bank[int(Sound::BreathRasp)];
    return visitorClip(Visitor(i),track?Call::Wind:Call::Idle);
}
// A private negative owner keeps playback on the effects bus. Only this
// voice can be stopped here, even if the same call is fading out of a raid.
void transport(App &app,int track=-1) {
    auto &audio=app.audio;
    if (track>=0 && app.window && !audio.out) {
        app.notify("Audio output unavailable");
        return;
    }
    audio.lock();
    auto &m=audio.mixer;
    const auto *sample=track<0 ? nullptr : &recording(app,track);
    bool stop=false;
    for (auto &v:m.voices)
        if (v.owner==tapeOwner) {
            stop|=v.data==sample;
            v={};
        }
    const bool muted=m.muted || m.master==0 || m.effects==0;
    if (sample && !muted && !stop) {
        if (folio::creature(app.archiveId)) {
            app.archiveClip=track ? (app.archiveId==10 ? 1 : 3) : 0;
            app.archiveStart=app.v.time;
        }
        m.play(*sample,{0,1,17000,0},.79f,1,tapeOwner);
        for (auto &v:m.voices)
            if (v.owner==tapeOwner) v.send=0;
    }
    audio.unlock();
    if (sample && muted) app.notify("Sound effects muted");
}
void selectForm(App &app,int form) {
    constexpr int n=int(std::size(recordings));
    form=(form+n)%n;
    if (form==app.archiveForm) return;
    if (hollowReel(app)) transport(app);
    app.archiveForm=form;
    app.archiveDrag=false;
}
bool viewAvailable(const App &app, int id, int view) {
    return (view == 2 && (id==hollowFile || motionAvailable(app, id))) ||
           folio::available(app.ui.platePath, id, view);
}
void selectFile(App &app, int id) {
    int selected = (id + folio::count) % folio::count;
    if (app.archiveId != selected) {
        if (soundStudy(app)) transport(app);
        if (app.archiveView==2 && (selected==hollowFile || app.archiveId==hollowFile))
            app.archiveView=0;
        app.chime();
    }
    app.archiveDrag = false;
    if (app.archiveView == 2 && motionAvailable(app, selected) != motionAvailable(app, app.archiveId))
        app.archiveView = 0;
    if (app.archiveId!=selected && (folio::creature(selected) || folio::creature(app.archiveId))) {
        app.archiveStart=app.v.time;
        app.archiveClip=0;
    }
    app.archiveId = selected;
    if (!viewAvailable(app, selected, app.archiveView))
        app.archiveView = 0;
}
void selectView(App &app, int view) {
    if (view != app.archiveView && viewAvailable(app, app.archiveId, view)) {
        if (soundStudy(app)) transport(app);
        app.archiveView = view;
        app.archiveDrag = false;
        app.archiveStart = app.v.time;
        app.chime();
    }
}
void caption(Ui &ui, float x, float y, float width, const char *note) {
    float size = width < 350 ? 15 : 17;
    std::istringstream words(note);
    string line, word;
    while (words >> word) {
        if (!line.empty() && ui.measure(line + " " + word, size) > width) {
            ui.text(x, y, line, size);
            line.clear();
            y += size + 7;
        }
        if (!line.empty())
            line += " ";
        line += word;
    }
    ui.text(x, y, line, size);
}
// Cache two small envelopes on a subject change. Audio samples are immutable
// after startup, so only the live playhead needs the audio stream lock.
float deck(App &app,float x,float width,Color accent) {
    auto &ui=app.ui;
    const int key=hollowReel(app)?app.archiveForm:folio::forms+app.archiveId;
    auto &m=app.audio.mixer;
    for (int track=0;track<2;++track) {
        float y=298+track*57;
        if (app.click && app.mx>=x && app.mx<x+width && app.my>=y && app.my<y+48) {
            app.click=false;
            transport(app,track);
        }
        if (app.archiveEnvelope!=key) {
            auto &bars=app.archiveBars[track];
            const auto &wave=recording(app,track);
            float peak=.001f;
            for (size_t j=0;j<bars.size();++j) {
                float power=0;
                for (size_t k=j*wave.size()/bars.size();k<(j+1)*wave.size()/bars.size();++k)
                    power+=wave[k]*wave[k];
                bars[j]=std::sqrt(power);
                peak=std::max(peak,bars[j]);
            }
            for (auto &bar:bars) bar/=peak;
        }
    }
    app.archiveEnvelope=key;
    int active=-1;
    float progress=0;
    app.audio.lock();
    for (const auto &v:m.voices)
        if (v.owner==tapeOwner && v.data) {
            active=int(v.data==&recording(app,1));
            progress=clamp(v.cursor/float(v.data->size()),0.f,1.f);
        }
    app.audio.unlock();
    for (int track=0;track<2;++track) {
        const float y=298+track*57;
        const bool over=app.mx>=x && app.mx<x+width && app.my>=y && app.my<y+48;
        const bool playing=active==track;
        Color colour=track ? accent : mint;
        ui.rect(x,y,width,48,ink,.93f);
        ui.rect(x,y,117,48,playing ? colour : over ? Color{.15f,.26f,.27f} : Color{.08f,.15f,.17f});
        if (playing) ui.rect(x+12,y+18,12,12,ink);
        else for (int j=0;j<6;++j) {
            float h=15-j*2.5f;
            ui.rect(x+13+2*j,y+24-.5f*h,2,h,colour);
        }
        ui.text(x+35,y+17,track ? "WARNING" : "PRESENCE",14,playing ? ink : white);
        const auto &bars=app.archiveBars[track];
        const float stride=(width-195)/bars.size(), start=x+129;
        for (size_t j=0;j<bars.size();++j) {
            float h=2+29*bars[j];
            ui.rect(start+j*stride,y+24-h*.5f,stride*.66f,h,colour,
                    playing && j>=progress*bars.size() ? .35f : .93f);
        }
        if (playing) ui.rect(start+progress*(width-195),y+4,2,40,white);
        auto ms=recording(app,track).size()*1000/Mixer::hz;
        ui.text(x+width-9,y+17,std::to_string(ms)+" MS",12,gray,1);
        ui.rect(x,y+47,width,1,colour,over || playing ? 1 : .36f);
    }
    return active==1 ? progress : -1.f;
}
void formButtons(App &app,float left,float frameWidth) {
    Ui &ui=app.ui;
    constexpr const char *forms[]={"RASP","VENIN","HALO","CANKER"};
    const float keyWidth=(frameWidth-15)/4;
    for (int i=0;i<4;++i) {
        float at=left+(keyWidth+5)*i;
        if (app.button(at,572,keyWidth,forms[i],false,40)) selectForm(app,i);
    }
    const Color accent=recordings[app.archiveForm].tint;
    ui.rect(left+(keyWidth+5)*app.archiveForm,609,keyWidth,3,accent);
}
float recordingPanel(App &app, float x, float width) {
    Ui &ui=app.ui;
    const auto &record=recordings[app.archiveForm];
    const Color accent=record.tint;
    ui.text(x,107,"THE HOLLOW",14,mint);
    ui.text(x+width,107,"TAPE    /    "+serial(app.archiveForm),14,gray,1);
    ui.text(x,139,record.name,37);
    ui.rect(x,190,width,1,gray,.34f);
    caption(ui,x,205,std::min(510.f,width),record.note);

    return deck(app,x,width,accent);
}
} // namespace

void App::stopRecording() {
    if(soundStudy(*this))transport(*this);
}

bool archiveEvent(App &app, const SDL_Event &e) {
    if (app.page != Archive || app.alive)
        return false;
    if (e.type == SDL_EVENT_MOUSE_BUTTON_UP || e.type == SDL_EVENT_WINDOW_FOCUS_LOST)
        app.archiveDrag = false;
    if (app.archiveId==hollowFile && e.type==SDL_EVENT_KEY_DOWN &&
        (e.key.scancode==SDL_SCANCODE_LEFT || e.key.scancode==SDL_SCANCODE_RIGHT)) {
        if (!e.key.repeat) selectForm(app,app.archiveForm+(e.key.scancode==SDL_SCANCODE_LEFT ? -1 : 1));
        return true;
    }
    if (soundStudy(app)) {
        if (e.type==SDL_EVENT_WINDOW_FOCUS_LOST) transport(app);
        if (e.type==SDL_EVENT_KEY_DOWN) {
            auto key=e.key.scancode;
            if (key==SDL_SCANCODE_Q || key==SDL_SCANCODE_E) {
                if (!e.key.repeat) transport(app,key==SDL_SCANCODE_E);
                return true;
            }
        }
    }
    if (app.archiveView == 2 && (hollowReel(app) || motionAvailable(app, app.archiveId))) {
        float &yaw=hollowReel(app) ? app.archiveBearing : app.archiveYaw;
        if (app.archiveDrag && e.type == SDL_EVENT_MOUSE_MOTION) {
            yaw = std::remainder(yaw + e.motion.xrel * .012f, 2 * pi);
            return true;
        }
        if (e.type == SDL_EVENT_KEY_DOWN &&
            (e.key.scancode == SDL_SCANCODE_A || e.key.scancode == SDL_SCANCODE_D)) {
            yaw = std::remainder(yaw + (e.key.scancode == SDL_SCANCODE_A ? -.24f : .24f), 2 * pi);
            return true;
        }
    }
    if (e.type == SDL_EVENT_MOUSE_WHEEL && e.wheel.y) {
        selectFile(app, app.archiveId + (e.wheel.y < 0 ? 1 : -1));
        return true;
    }
    if (e.type != SDL_EVENT_KEY_DOWN)
        return false;
    switch (e.key.scancode) {
    case SDL_SCANCODE_LEFT:
    case SDL_SCANCODE_UP:
        selectFile(app, app.archiveId - 1);
        return true;
    case SDL_SCANCODE_RIGHT:
    case SDL_SCANCODE_DOWN:
        selectFile(app, app.archiveId + 1);
        return true;
    case SDL_SCANCODE_1:
    case SDL_SCANCODE_2:
    case SDL_SCANCODE_3:
        selectView(app, e.key.scancode - SDL_SCANCODE_1);
        return true;
    case SDL_SCANCODE_SPACE:
        if (!e.key.repeat) {
            for (int i = 1; i < folio::views; ++i) {
                int next = (app.archiveView + i) % folio::views;
                if (viewAvailable(app, app.archiveId, next)) {
                    selectView(app, next);
                    break;
                }
            }
        }
        return true;
    default:
        return false;
    }
}

void App::archive() {
    if (alive) {
        show(Help);
        return;
    }
    archiveId = clamp(archiveId, 0, folio::count - 1);
    archiveForm = clamp(archiveForm,0,int(std::size(recordings))-1);
    if (!viewAvailable(*this, archiveId, archiveView))
        archiveView = 0;
    const float right = ui.w - 52;
    constexpr Color paper{.061f, .092f, .126f};
    ui.rect(0, 0, ui.w, 720, {.015f, .022f, .046f}, .88f);
    for (int j = 0; j < 3; ++j)
        ui.rect(52 + 7 * j, 31, 4, 23, orange);
    ui.text(86, 26, "FIELD ARCHIVE", 29);
    const float tab = (right - 336) / std::size(labels);
    for (int i = 0; i < int(std::size(labels)); ++i) {
        float x = 344 + i * tab;
        if (button(x, 18, tab - 8, labels[i]))
            selectFile(*this, groups[i]);
    }
    ui.rect(52, 72, ui.w - 104, 1, gray, .38f);
    ui.rect(52, 631, ui.w - 104, 1, gray, .32f);
    if (button(52, 646, 174, "ESC    SAFEHOUSE", false, 40)) {
        show(Base);
        return;
    }
    if (hollowReel(*this))
        ui.text(251,659,"LEFT / RIGHT    Tapes       Q    Presence       E    Warning",14,gray);
    else if(archiveId==hollowFile)
        ui.text(251,659,"LEFT / RIGHT    Form       UP / DOWN    File       Space    View",14,gray);
    else if(soundStudy(*this))
        ui.text(251,659,"Arrows   /   Browse      Q   Presence       E   Warning",14,gray);
    else
        ui.text(251, 659, "Arrows or wheel   /   Browse       Space   /   Change view", 14, gray);
    if (button(right - 336, 646, 162, "<   PREVIOUS", false, 40))
        selectFile(*this, archiveId - 1);
    if (button(right - 162, 646, 162, "NEXT   >", false, 40))
        selectFile(*this, archiveId + 1);

    int group = groupOf(archiveId);
    float list = clamp(.2f * ui.w, 216.f, 300.f);
    ui.rect(344 + group * tab, 54, tab - 8, 3, orange);
    const int stride=group==2 ? 36:49,row=group==2 ? 33:43;
    int hovered = -1;
    if (mx >= 52 && mx < 52 + list && my >= 130 && (my - 130) % stride < row)
        hovered = groups[group] + (my - 130) / stride;
    if (click && hovered >= 0 && hovered < groups[group + 1]) {
        click = false;
        selectFile(*this, hovered);
    }
    ui.text(52, 96, "INDEX", 14, mint);
    ui.text(52 + list, 96, serial(archiveId) + "    /    " + std::to_string(folio::count), 14, gray, 1);
    for (int id = groups[group]; id < groups[group + 1]; ++id) {
        float y = 130 + (id - groups[group]) * stride;
        bool over = hovered == id, selected = id == archiveId;
        ui.rect(52, y, list, row,
                selected ? Color{.14f, .176f, .22f}
                : over   ? Color{.11f, .19f, .2f}
                         : paper,
                .92f);
        ui.rect(52, y + row-1, list, 1, selected ? orange : gray, selected ? 1 : .21f);
        if (selected)
            ui.rect(52, y, 3, row, orange);
        ui.portrait(id,57,y+2,row-5,row-5,selected || over ? 1.f : .83f);
        float size = std::min(16.f, (list - 66) / std::max(1.f, ui.measure(files[id].name, 1)));
        ui.text(62+row, y + row*.5f-8, files[id].name, size, over ? mint : white);
        if (id==hollowFile || folio::creature(id)) {
            constexpr int bars[]={5,12,19,8,14,5};
            for (int j=0;j<6;++j)
                ui.rect(52+list-36+4*j,y+row*.5f-bars[j]*.5f,2,bars[j],mint);
        }
    }
    if (group==2 && button(52,577,list,"HORROR GUIDE",true,39)) {
        report=archiveForm;
        for(int i=4;i<bestiary::count;++i)if(bestiary::reports[i].plate==archiveId)report=i;
        show(FieldGuide);
        return;
    }
    if (archiveId < 3 && button(52, 292, list, "TRADE + CONTRACTS", false, 42)) {
        if (vendor == archiveId)
            show(Shop);
        else
            visit(recommended(archiveId));
        return;
    }

    float printX = 52 + list + 24;
    float printW = std::min(640.f, ui.w - 152 - list - std::max(300.f, .34f * ui.w));
    float x = printX + printW + 24, w = right - x;
    auto &entry = files[archiveId];
    float warning=-1;
    const bool hollow=archiveId==hollowFile;
    if(hollow) formButtons(*this,printX,printW);
    if (hollowReel(*this)) warning=recordingPanel(*this,x,w);
    else {
        bool rumour = !std::strcmp(entry.status, "RUMOUR");
        ui.text(x, 107, entry.status, 14, rumour || archiveId>=folio::preview ? orange : mint);
        ui.text(right, 107, "FILE    /    " + serial(archiveId), 14, gray, 1);
        const char *name=hollow ? recordings[archiveForm].name : entry.name;
        ui.text(x, 141, name, std::min(37.f, w / std::max(1.f, ui.measure(name, 1))));
        ui.text(x, 195, entry.role, 16, mint);
        ui.rect(x, 226, w, 1, gray, .34f);
        if(soundStudy(*this)) {
            for(const auto &r:bestiary::reports)if(r.plate==archiveId) {
                caption(ui,x,242,w,r.threat);
                break;
            }
            warning=deck(*this,x,w,orange);
        } else caption(ui, x, 247, std::min(510.f, w), hollow ? recordings[archiveForm].note : entry.note);
    }
    ui.text(x, 423, "VIEW", 14, mint);
    auto view = [&](int n, float left, float y, float size, const char *name) {
        if (!viewAvailable(*this, archiveId, n)) {
            ui.rect(left, y, size, 42, paper, .5f);
            ui.text(left + size * .5f, y + 14, name, 14, steel, .5f);
            return;
        }
        if (button(left, y, size, name, false, 42))
            selectView(*this, n);
    };
    float firstWidth = (w - 10) * .5f;
    view(0, x, 453, firstWidth, "1    FULL BODY");
    view(1, x + firstWidth + 10, 453, firstWidth, "2    HEADSHOT");
    if (archiveId < 3)
        view(2, x, 503, w, "3    FIRST EDITION");
    else if (archiveId==hollowFile)
        view(2, x, 503, w, "3    FIELD RECORDINGS");
    else if (motionAvailable(*this, archiveId))
        view(2, x, 503, w, folio::creature(archiveId)?"3    MOTION + SOUND":"3    MOTION STUDY");
    if (viewAvailable(*this, archiveId, archiveView)) {
        bool old = archiveView == 2;
        ui.rect(archiveView == 1 ? x + firstWidth + 10 : x, old ? 543 : 493, old ? w : firstWidth, 3,
                orange);
    }
    ui.rect(x, 566, w, 1, gray, .34f);
    ui.text(x, 584, "LOCATION", 13, gray);
    ui.text(right, 582, hollow ? recordings[archiveForm].place : entry.place, 16, white, 1);

    if (hollowReel(*this) || (archiveView == 2 && motionAvailable(*this, archiveId))) {
        constexpr float top = 91, height = 465;
        if (click && mx >= printX && mx < printX + printW && my >= top && my < top + height) {
            archiveDrag = true;
            click = false;
        }
        ui.rect(printX - 1, top - 1, printW + 2, height + 2, steel);
        for (int row = 0; row < 36; ++row) {
            float f = std::abs(row / 36.f - .39f);
            ui.rect(printX, top + row * height / 36, printW, height / 36 + .1f,
                    {.165f - f * .19f, .153f - f * .128f, .251f - f * .233f});
        }
        for (int i = 0; i < 21; ++i) {
            float y = top + height * (.97748f - .04245f * i);
            float length = i % 5 ? 8 : 21;
            ui.rect(printX + 7, y, length, 1, gray, .51f);
            ui.rect(printX + printW - length - 7, y, length, 1, gray, .51f);
        }
        ui.text(printX + printW * .5f, top + 8, "DRAG   /   A   D     TO ROTATE", 12, gray, .5f);
        ui.rect(printX + 32, top + height * .97748f, printW - 64, 1, mint, .48f);
        if (hollowReel(*this)) {
            if (scene.program) {
                ui.flush();
                scene.hollowPreview(game,v,Hollow(archiveForm),archiveBearing,warning,
                                    printX,top,printW,height);
            }
            return;
        }
        constexpr const char *studies[][4] = {
            {"WAIT","RISE","TURN","SING"}, {"FLOAT","BREACH","TRACK","REACH"},
            {"IDLE","LIMP","LISTEN","CALL"}, {"GRAZE","WALK","LISTEN","BOW"},
            {"IDLE","TRUDGE","CHECK","REACH"}, {"IDLE","STRIDE","SWAY","TOLL"},
            {}, {"PERCH","FLY","SENSE","DIVE"}, {"IDLE","PACE","INSPECT","PUNCH"},
            {"TUNE","WALK","RECEIVE","RETURN"}, {"WATCH","WADE","FOCUS","EXPOSE"},
            {"BANK","TRUDGE","SCENT","VENT"}};
        constexpr const char *human[]={"IDLE","WALK","CROUCH","SEARCH"};
        const auto *verbs=folio::creature(archiveId)?studies[archiveId-9]:human;
        float size = (printW - 15) / 4;
        for (int j = 0; j < 4; j++) {
            float left = printX + (size + 5) * j;
            if (button(left, 572, size, verbs[j], false, 40)) {
                archiveClip = j;
                archiveStart = v.time;
                chime();
            }
            if (archiveClip == j)
                ui.rect(left, 609, size, 3, orange);
        }
        if (scene.program) {
            ui.flush();
            if (folio::creature(archiveId))
                scene.horrorPreview(archiveId,archiveClip,v.time-archiveStart,archiveYaw,printX,top,printW,height);
            else scene.preview(MotionBank::outfit(archiveId),Motion(archiveClip),v.time-archiveStart,
                               archiveYaw,printX,top,printW,height);
        }
        return;
    }

    float ratio = float(folio::width) / folio::height(archiveView);
    float iw = std::min(printW, (hollow?465.f:530.f) * ratio), ih = iw / ratio;
    float ix = printX + (printW - iw) * .5f, iy = (hollow?323.5f:350.f) - ih * .5f;
    ui.rect(ix - 1, iy - 1, iw + 2, ih + 2, steel);
    const bool variant=hollow && archiveForm>0;
    const int formView=archiveView==1 ? folio::formHead : folio::study;
    if (!ui.plate(variant?archiveForm:archiveId, variant?formView:archiveView, ix, iy, iw, ih)) {
        ui.rect(ix, iy, iw, ih, paper);
        ui.text(ix + iw * .5f, 343, "Illustration unavailable", 16, gray, .5f);
    }
}
} // namespace dc
