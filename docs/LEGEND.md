# Word gets round: information, and the legend that grows out of it
**Being written. The next section is fixed: Ripples can be built on it.**

## The record of deeds
What really happened, apart from anything said about it. `BCCore/Public/Interfaces/BCRecordInterface.h`, `IBCRecordInterface::Get(this)`, server only, saved as `record`.
| Field | |
|---|---|
| `Id` | counts up from 1, never used twice, the same after loading |
| `Deed`, `Detail`, `How` | `EBCDeed` of BCLife; a more exact word; `door con dark wages notes` |
| `Doers` | cast ids, the first one did it |
| `Victim`, `Dead` | resident id; the names of everybody who died of it |
| `Cents`, `Things` | taken or given; objects `{Id, Mark, Count, Cents, From, To}` |
| `Place`, `Town`, `Position`, `Hours`, `Mission` | where and when (total game hours) |

`OnDeed(Id, bNew)` tells of new and grown deeds. `WriteDeed`, `WriteThing`, `WriteHow` add what no event tells. Small deeds are dropped after a while; those with somebody dead, or $20 and more, never.
Nobody in the game world may use it as knowledge: whoever wants to know something learns it through the word (`IBCWordInterface`).
