#!/bin/sh
# Merges a pull request if every check passed on its last commit and it
# contains all of master. "gh pr checks" is no guard: it accepts cancelled ones.
set -eu

pr=${1:?usage: tools/merge-pr.sh NUMBER}

head=$(gh pr view "$pr" --json headRefOid --jq .headRefOid)
base=$(gh pr view "$pr" --json baseRefName --jq .baseRefName)
checks=$(gh pr view "$pr" --json statusCheckRollup --jq '.statusCheckRollup[] | .conclusion // .state // "" | if . == "" then "RUNNING" else . end')
behind=$(gh api "repos/{owner}/{repo}/compare/$base...$head" --jq .behind_by)

if [ "$base" != master ]; then
	echo "refused: #$pr targets $base, not master" >&2
	exit 1
fi

if [ -z "$checks" ] || echo "$checks" | grep -qvx SUCCESS; then
	echo "refused: checks of #$pr:" ${checks:-none} >&2
	exit 1
fi

if [ "$behind" != 0 ]; then
	echo "refused: #$pr lacks $behind commits of master" >&2
	exit 1
fi

gh pr merge "$pr" --merge --delete-branch --match-head-commit "$head"
