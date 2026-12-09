"""Read public signer fingerprints from APK v2 blocks; does not verify signatures.
Format: https://source.android.com/docs/security/features/apksigning/v2
"""
from pathlib import Path
import hashlib
import json
import struct
import sys
from cryptography import x509
from cryptography.hazmat.primitives.serialization import Encoding, PublicFormat


def lp(data, start):
    if start < 0 or start + 4 > len(data): raise ValueError('missing length')
    length = struct.unpack_from('<I', data, start)[0]
    end = start + 4 + length
    if end > len(data): raise ValueError('truncated value')
    return data[start+4:end], end


def read(path):
    data = Path(path).read_bytes()
    end = data.rfind(b'PK\x05\x06', max(0, len(data)-65557))
    if end < 0 or end + 22 + struct.unpack_from('<H', data, end+20)[0] != len(data):
        raise ValueError('invalid ZIP end record')
    size, central = struct.unpack_from('<II', data, end+12)
    if central + size != end or data[central-16:central] != b'APK Sig Block 42':
        raise ValueError('missing APK signing block')
    length = struct.unpack_from('<Q', data, central-24)[0]
    start = central-length-8
    if start < 0 or struct.unpack_from('<Q', data, start)[0] != length:
        raise ValueError('inconsistent signing block')
    at, stop, blocks = start+8, central-24, {}
    while at < stop:
        length = struct.unpack_from('<Q', data, at)[0]
        if length < 4 or at+8+length > stop: raise ValueError('invalid signing entry')
        key = struct.unpack_from('<I', data, at+8)[0]
        if key in blocks: raise ValueError('duplicate signing block ID')
        blocks[key] = data[at+12:at+8+length]
        at += 8+length
    if at != stop: raise ValueError('signing block overlap')
    signers, end = lp(blocks[0x7109871a], 0)
    if end != len(blocks[0x7109871a]): raise ValueError('extra v2 data')
    at, result = 0, []
    while at < len(signers):
        signer, at = lp(signers, at)
        signed, after = lp(signer, 0)
        signatures, after = lp(signer, after)
        public, after = lp(signer, after)
        if after != len(signer): raise ValueError('extra signer data')
        digests, pos = lp(signed, 0)
        certs, pos = lp(signed, pos)
        attributes, pos = lp(signed, pos)
        trailing_signed_data = signed[pos:]  # Preserve uninterpreted tail; this reader is not a signature verifier.
        first, _ = lp(certs, 0)
        cert = x509.load_der_x509_certificate(first)
        if cert.public_key().public_bytes(Encoding.DER, PublicFormat.SubjectPublicKeyInfo) != public:
            raise ValueError('certificate key mismatch')
        result.append({'certificate_sha256':hashlib.sha256(first).hexdigest(),
                       'public_key_sha256':hashlib.sha256(public).hexdigest(),
                       'signed_data_tail_bytes':len(trailing_signed_data),
                       'signed_data_tail_all_zero':not any(trailing_signed_data),
                       'subject':cert.subject.rfc4514_string(),
                       'issuer':cert.issuer.rfc4514_string(),
                       'valid_from':cert.not_valid_before_utc.isoformat(),
                       'valid_until':cert.not_valid_after_utc.isoformat()})
    if not result: raise ValueError('empty signer set')
    return {'apk':str(path),'apk_sha256':hashlib.sha256(data).hexdigest(),
            'signing_block_ids':[f'0x{k:08x}' for k in blocks],
            'v2_signers':result,'scope':'public certificate identity extraction, not cryptographic APK verification'}

if __name__ == '__main__':
    print(json.dumps([read(path) for path in sys.argv[1:]],indent=2))
