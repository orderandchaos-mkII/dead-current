// The DC17 FS01 record is shared by the host, client and browser. A batch
// stores a catalogue ID, never a client-selected output, price or deadline.
namespace facility {
enum Station : uint8_t { Service,Generator,Cutting,Medical,Weapons,Mods,Armour,Dry,Galley,Stations };
constexpr int toolCount=MatOpticKey-MatSnips+1;
constexpr int stockTypes=MatVice-MatLoom+1;
constexpr int hand=Stations, lines=Stations+1;
constexpr int fuel=6;
constexpr Item salvage[]{MatPlate,MatTile,Tape,Motor,MatShuttle,MatFilter,MatBlank,MatCloth};
using Manifest=std::array<int,std::size(salvage)>;
struct Batch {
    uint32_t due=0;
    uint16_t owned=0; // Physical tools deposited with this order, as opposed to a trader loan.
    uint8_t order=0,loss=0;
    bool ready(uint32_t now) const {return order && now>=due;}
    bool running(uint32_t now) const {return order && now<due;}
};
struct State {
    std::array<Batch,lines> batches{};
    std::array<uint16_t,stockTypes> locker{};
    std::array<uint8_t,std::size(salvage)> recovered{};
    std::array<uint8_t,Stations> tiers{0,0,0,0,0,0,0,1,0};
    uint8_t power=0;
    int capacity() const {
        int level=tiers[Generator];
        return level>0 && level<=3 ? 6<<level : 0;
    }
    // Storage is a dedicated parts locker. It never competes with bought
    // shelves or contract rows for the 256 addressable cells in the stash.
    int room() const {return tiers[Dry]==3 ? 96 : tiers[Dry]==2 ? 32 : 0;}
    int used() const;
    bool valid(int done) const;
    bool fresh() const;
};
static_assert(sizeof(Batch)==8 && sizeof(State)==164);
}
