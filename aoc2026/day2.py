from functools import reduce
from typing import List

def next_pos(pos: int, cmd: int) -> int:
    local_pos = pos%6
    # -1 inside the modulus and then +1 outside converts 0-5 -> 1-6
    dist = (6 - local_pos + cmd - 1) %6 +1
    return pos+dist


def part1(in_str: str) -> int:
    VOCAB = 'roygbv'
    in_cmds = [VOCAB.index(c) for c in in_str]

    sol = reduce(next_pos, in_cmds, 0)
    return sol

def part2(in_str: str) -> int:
    VOCAB = 'roygbv'
    in_cmds = [VOCAB.index(c) for c in in_str]

    def priority(local_pos:int, cmd_val: int) -> int:
        rev = 6 - cmd_val - 1
        return (rev + local_pos + 1)%6

    def get_next_priority_cmd(pos: int, cmds: List[int]) -> int:
        """Mutates `cmds` to remove a single command"""
        local_pos = pos % 6

        cmds.sort(key=lambda c: priority(local_pos, c))
        selected_cmd = cmds.pop(0)
        return selected_cmd

    pos = 0
    while in_cmds:
        c = get_next_priority_cmd(pos, in_cmds)
        pos = next_pos(pos, c)

    return pos

if __name__ == '__main__':
    assert(part1('obbvb') == 16)
    assert(part1('roygbv') == 11)
    assert(part1('vbgyor') == 30)
    assert(part1('vvvvvv') == 35)

    in_str = 'ryyrvrbobvovorobrvvobbororboyvvrbobroboborovboryroyorrooorbborboboyooovrrorovrvbrrryooooorrbrorrrybyrrvyrbborooroooryboyvvybybrbrovyrrrobbrbyybrrvrrryovrovyyvyrrborobrvrobryyrborvovrrrroorrrvryryrryyovbvyboybvoorrbybbrvrbvooyoybborbybvboooorvoyrybrbbrrbbryobrrbrrbrrrooyrrrovvrbrrrbrobrobboyrrrbrororbvrrybvoyovyvbbbrooyvbrrooboobrbrbrborrrryrvborboororryvbrrbrrrbbyobbrryoovbbbyoobbryboobrrrborbbrorvyybvborvoorobrbyrrvbyorybbvbyobboryoorrbvorvbbbyvoryorybrbroobrorryyyroorbovbybrrbrrobbbbvorovryrovbrrrrybrorbryboorvboyrvoorrrbrbvovbbvrvrororobbbrrvroooyobvooyvrbrroyrrroryvrbboyrrvorooorybbyvorrorobbrorbborrbbbbvovryvbvbvvooybbboyyrbrvyvrroobobroyoorroyroovoobborrobyroobrboroooovoobbbvrorrrovrbrybbvbyobyrbbybrbyoroyobbbrvrvyrrobyoobrorvyoroborrorroryoyboyvooobbobyvvbyrbrrbbbrroroyrorbvororrooybobroobrrbbrrorbrboobrbobbrboyvvboooryrorvrvrbrbovrrrrbvrorrooroobyoobbyboryrvryrbbrorybyoooorbrrbobbyooryborybvbybrovobroyyovvvrvoyrovryvroybrvvyroyboooybooyorrorbrobobvoyoobyryyryvoobovbyybovybovoryrorrvrorrybyybrrboo'
    print(part1(in_str))

    assert(part2('rybryb') == 32)
    assert(part2('vrvbvg') == 33)
    assert(part2('groovyyoyo') == 55)
    assert(part2('roygbvroygbvroygbv') == 103)
    print(part2(in_str))

