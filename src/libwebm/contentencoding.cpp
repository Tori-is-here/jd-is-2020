// Copyright (c) 2012 The WebM project authors. All Rights Reserved.
//
// Use of this source code is governed by a BSD-style license
// that can be found in the LICENSE file in the root of the source
// tree. An additional intellectual property rights grant can be found
// in the file PATENTS.  All contributing project authors may
// be found in the AUTHORS file in the root of the source tree.
//
// Altered from the original: the game keeps its own edited copy of this library,
// split into one file per class. The way it is split here, and the names of the
// files and functions that the public version does not have, are guesses.

#include "mkvparser.hpp"

using namespace mkvparser;


ContentEncoding::ContentCompression::ContentCompression()
    : algo(0) {
}

ContentEncoding::ContentCompression::~ContentCompression() {
}

ContentEncoding::ContentEncryption::ContentEncryption()
    : algo(0),
      sig_algo(0),
      sig_hash_algo(0) {
}

ContentEncoding::ContentEncryption::~ContentEncryption() {
}

ContentEncoding::ContentEncoding()
    : encoding_order_(0),
      encoding_scope_(1),
      encoding_type_(0) {
}

ContentEncoding::~ContentEncoding() {
  {
    compression_entries_t::iterator i = compression_entries_.begin();
    const compression_entries_t::iterator j = compression_entries_.end();

    for (; i != j; ++i)
      delete *i;
  }

  {
    encryption_entries_t::iterator i = encryption_entries_.begin();
    const encryption_entries_t::iterator j = encryption_entries_.end();

    for (; i != j; ++i)
      delete *i;
  }
}

long ContentEncoding::ParseContentEncAESSettingsEntry(
    long long start,
    long long size,
    IMkvReader* pReader,
    ContentEncAESSettings* aes) {
  assert(pReader);
  assert(aes);

  long long pos = start;
  const long long stop = start + size;

  while (pos < stop) {
    long long id, size;
    const long status = ParseElementHeader(pReader,
                                           pos,
                                           stop,
                                           id,
                                           size);
    if (status < 0)  //error
      return status;

    if (id == 0x7E8) {
      // AESSettingsCipherMode
      aes->cipher_mode = UnserializeUInt(pReader, pos, size);
      if (aes->cipher_mode != 1)
        return E_FILE_FORMAT_INVALID;
    }

    pos += size;  //consume payload
    assert(pos <= stop);
  }

  return 0;
}

long ContentEncoding::ParseContentEncodingEntry(long long start,
                                                long long size,
                                                IMkvReader* pReader) {
  assert(pReader);

  long long pos = start;
  const long long stop = start + size;

  while (pos < stop) {
    long long id, size;
    long status = ParseElementHeader(pReader,
                                     pos,
                                     stop,
                                     id,
                                     size);
    if (status < 0)  //error
      return status;

    switch (id) {
      case 0x1031:
        // ContentEncodingOrder
        encoding_order_ = UnserializeUInt(pReader, pos, size);
        break;

      case 0x1032:
        // ContentEncodingScope
        encoding_scope_ = UnserializeUInt(pReader, pos, size);
        if (encoding_scope_ < 1)
          return -1;
        break;

      case 0x1033:
        // ContentEncodingType
        encoding_type_ = UnserializeUInt(pReader, pos, size);
        break;

      case 0x1035: {
        // ContentEncryption ID
        ContentEncryption* const encryption = new ContentEncryption();
        if (!encryption)
          return -1;

        status = ParseEncryptionEntry(pos, size, pReader, encryption);
        if (status) {
          delete encryption;
          return status;
        }

        encryption_entries_.push_back(encryption);
        break;
      }
    }

    pos += size;  //consume payload
    assert(pos <= stop);
  }

  assert(pos == stop);
  return 0;
}

// Reads an element's payload into a buffer. The name is a guess.
static long ReadBuffer(ContentEncoding::buffer_t& buf,
                       IMkvReader* pReader,
                       long long pos,
                       long long size) {
  buf.clear();

  if (size <= 0)
    return E_FILE_FORMAT_INVALID;

  const size_t buflen = static_cast<size_t>(size);

  buf.reserve(buflen);
  if (buf.capacity() < buflen)
    return -1;

  buf.resize(buflen);

  return pReader->Read(pos, buflen, &buf[0]);
}

long ContentEncoding::ParseEncryptionEntry(
    long long start,
    long long size,
    IMkvReader* pReader,
    ContentEncryption* encryption) {
  assert(pReader);
  assert(encryption);

  long long pos = start;
  const long long stop = start + size;

  while (pos < stop) {
    long long id, size;
    const long status = ParseElementHeader(pReader,
                                           pos,
                                           stop,
                                           id,
                                           size);
    if (status < 0)  //error
      return status;

    if (id == 0x7E1) {
      // ContentEncAlgo
      encryption->algo = UnserializeUInt(pReader, pos, size);
      if (encryption->algo != 5)
        return E_FILE_FORMAT_INVALID;
    } else if (id == 0x7E2) {
      // ContentEncKeyID
      if (ReadBuffer(encryption->key_id, pReader, pos, size))
        return status;
    } else if (id == 0x7E3) {
      // ContentSignature
      if (ReadBuffer(encryption->signature, pReader, pos, size))
        return status;
    } else if (id == 0x7E4) {
      // ContentSigKeyID
      if (ReadBuffer(encryption->sig_key_id, pReader, pos, size))
        return status;
    } else if (id == 0x7E5) {
      // ContentSigAlgo
      encryption->sig_algo = UnserializeUInt(pReader, pos, size);
    } else if (id == 0x7E6) {
      // ContentSigHashAlgo
      encryption->sig_hash_algo = UnserializeUInt(pReader, pos, size);
    } else if (id == 0x7E7) {
      // ContentEncAESSettings
      const long status = ParseContentEncAESSettingsEntry(
          pos,
          size,
          pReader,
          &encryption->aes_settings);
      if (status)
        return status;
    }

    pos += size;  //consume payload
    assert(pos <= stop);
  }

  return 0;
}
