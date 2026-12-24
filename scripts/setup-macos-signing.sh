#!/usr/bin/env bash
# Run once on the Mac holding both Developer ID identities.
set -euo pipefail
set +x

repo=yasuyuki-baba/cheapsynth01
environment=macos-signing
api="repos/$repo/environments/$environment"
if [[ $# != 2 || ! -s "$1" || ! "$2" =~ ^[A-Z0-9]{10}$ ]]; then
  echo "Usage: bash $0 /path/to/DeveloperID.p12 TEAMID1234" >&2
  exit 2
fi

# Preserve protection rules on existing environments. Never upload secrets
# until the only allowed deployment is the main branch.
environments=$(gh api "repos/$repo/environments" --paginate --jq '.environments[].name')
if ! grep -Fxq "$environment" <<< "$environments"; then
  gh api --method PUT "$api" --silent \
    -F 'deployment_branch_policy[protected_branches]=false' \
    -F 'deployment_branch_policy[custom_branch_policies]=true'
fi
if [[ $(gh api "$api" --jq '.deployment_branch_policy.custom_branch_policies') != true ]]; then
  echo "Choose Selected branches and tags for $environment and allow only the main branch." >&2
  exit 1
fi

policies="$api/deployment-branch-policies"
if [[ $(gh api "$policies" --jq '.total_count') == 0 ]]; then
  gh api --method POST "$policies" --silent -f name=main -f type=branch
fi
rule=$(gh api "$policies" --jq 'select(.total_count == 1) | .branch_policies[0] | .type + ":" + .name')
if [[ "$rule" != branch:main ]]; then
  echo "Restrict $environment to the main branch before adding credentials." >&2
  exit 1
fi

target=(--repo "$repo" --env "$environment")
gh variable set APPLE_TEAM_ID "${target[@]}" --body "$2"
base64 < "$1" | tr -d '\r\n' | gh secret set APPLE_SIGNING_P12_BASE64 "${target[@]}"
for key in APPLE_SIGNING_P12_PASSWORD APPLE_NOTARY_EMAIL APPLE_NOTARY_PASSWORD; do
  echo "Enter $key"
  gh secret set "$key" "${target[@]}"
done
