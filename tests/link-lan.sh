#!/usr/bin/env bash
# No egress. Two fresh network stacks have only the ends of one veth pair.
set -eu
if [[ ${1:-} != --inside ]]; then
    for tool in ip nsenter unshare; do command -v "$tool" >/dev/null || exit 77; done
    unshare --user --map-root-user --net true || exit 77
    exec unshare --user --map-root-user --net bash "$0" --inside "$@"
fi
shift
unshare --net sleep 90 &
child=$!
trap 'kill "$child" 2>/dev/null || true; wait "$child" || true' EXIT
for attempt in {1..100}; do
    [[ /proc/$$/ns/net -ef /proc/$child/ns/net ]] || break
    sleep 0.02
done
[[ ! /proc/$$/ns/net -ef /proc/$child/ns/net ]]
ip link add listener type veth peer name publisher netns "$child" || exit 77
peer=(nsenter -t "$child" -n)
ip link set listener up
"${peer[@]}" ip link set publisher up
ip address add 192.168.42.1/24 dev listener
"${peer[@]}" ip address add 192.168.42.2/24 dev publisher
ip -6 address add fd00:42::1/64 dev listener nodad
"${peer[@]}" ip -6 address add fd00:42::2/64 dev publisher nodad
export LINK_TEST_NAMESPACE=$child
for protocol in ipv4 ipv6; do
    LINK_TEST_PROTOCOL=$protocol "$1" --link
done
