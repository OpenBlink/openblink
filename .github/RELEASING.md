# OpenBlink releases

Keep `.github/release-status` at `hold` until the official mruby/c
release containing `625769f` has been adopted by both dependencies,
consumer and hardware checks are complete, and the fixed dependencies
are published. In a reviewed change, raise the Registry dependency
floor to the fixed release and change the status to `ready`. Leave the
public manifest Registry-only.

Before tagging, configure the `staging` and `production` environments,
the repository variable `ESP_REGISTRY_STAGING_NAMESPACE`, and the ESP
Registry trusted uploaders for `.github/workflows/release.yml` and the
respective environments. Configure protected release tags, and allow
only the `v*` tag policy in production. Require an independent production
reviewer, prevent self-approval, and disable administrator bypass.

The owner pushes the protected tag for the reviewed commit in main.
CI packs one archive and installs the exact staged version and the
production dependency floor on ESP32 and ESP32-S3. After approval,
production attests and uploads that same archive. GitHub Release is
created only after the production install checks pass.

If a workflow fails after upload, verify the existing Registry version
and archive digest before resuming downstream checks; do not overwrite
the published version or attempt to publish a different archive under
the same tag.
