"""Model A/B update decisions and authenticated manifests in memory."""
import hashlib
import hmac
import json


def manifest(slot, board, version, image):
    return dict(slot=slot, board=board, version=version,
                length=len(image), sha256=hashlib.sha256(image).hexdigest())


def canonical(fields):
    return json.dumps(fields, sort_keys=True, separators=(",", ":")).encode("utf-8")


def accept(fields, image, tag, key, confirmed_version):
    if not hmac.compare_digest(hmac.digest(key, canonical(fields), "sha256"), tag):
        return "untrusted metadata"
    if fields["board"] != "demo-board" or fields["version"] <= confirmed_version:
        return "incompatible"
    if len(image) != fields["length"] or hashlib.sha256(image).hexdigest() != fields["sha256"]:
        return "damaged image"
    return "trial B"


def boot(confirmed, candidate, health_report):
    if candidate is None:
        return confirmed
    if health_report == "ready":
        return candidate
    return confirmed


def main():
    # A disposable classroom key generated for this process only.
    import secrets
    key = secrets.token_bytes(32)
    image = b"demo firmware version 2"
    fields = manifest("B", "demo-board", 2, image)
    tag = hmac.digest(key, canonical(fields), "sha256")
    for blob, version, expected in [(image, 1, "trial B"), (image[:-1], 1, "damaged image"),
                                    (image, 2, "incompatible")]:
        result = accept(fields, blob, tag, key, version)
        assert result == expected
        print(result)
    changed = dict(fields, version=3)
    print(accept(changed, image, tag, key, 1))
    print("failed self-test ->", boot("A", "B", "timeout"))
    print("confirmed ->", boot("A", "B", "ready"))


if __name__ == "__main__":
    main()
