#!/usr/bin/env bash
set -euo pipefail

fail() {
  printf '::error::%s\n' "$1" >&2
  exit 1
}

[[ "$GITHUB_EVENT_NAME" == push && "$GITHUB_REF" == "refs/tags/$GITHUB_REF_NAME" &&
   "$GITHUB_REF_NAME" == v* && "$GITHUB_REF_PROTECTED" == true ]] ||
  fail "Expected a protected v* tag push"
jq -e '.deleted == false' "$GITHUB_EVENT_PATH" >/dev/null || fail "Expected a non-deletion tag push"
commit=$(git rev-parse --verify "$GITHUB_REF^{commit}")
[[ "$commit" == "$(git rev-parse HEAD)" && "$commit" == "$(git rev-parse "$GITHUB_SHA^{commit}")" ]] ||
  fail "Tag, push event, and checkout must point to the same commit"
git merge-base --is-ancestor "$commit" refs/remotes/origin/main ||
  fail "The tagged commit must be in main history"

gh api "repos/$GITHUB_REPOSITORY/environments/staging" --jq '.name' |
  grep -Fxq staging || fail "Configure the staging environment before releasing"
endpoint="repos/$GITHUB_REPOSITORY/environments/production"
gh api "$endpoint" | jq -e '
  .can_admins_bypass == false and
  .deployment_branch_policy.protected_branches == false and
  .deployment_branch_policy.custom_branch_policies == true and
  any(.protection_rules[]; .type == "required_reviewers" and .prevent_self_review == true and
    (.reviewers | type == "array" and length > 0))
' >/dev/null || fail "Production must require reviewers and disallow self-review and administrator bypass"
gh api --paginate --slurp "$endpoint/deployment-branch-policies?per_page=100" | jq -e '
  ([.[].branch_policies[] | {type, name}] == [{type: "tag", name: "v*"}])
' >/dev/null || fail "Production must allow only the v* tag policy"
