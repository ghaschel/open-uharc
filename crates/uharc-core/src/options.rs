//! Typed codec settings and their existing UHARC wire representation.
//!
//! Requested dictionary policy is distinct from the window described by an
//! archive. In particular, disabling ALZ matching still writes a 1 KiB window
//! descriptor. A decoder cannot recover that encoder policy from the header.
//! These types introduce no new modes, format limits or tuning switches.

use crate::error::CodecError;

/// The eight compression choices supported by the current encoder.
///
/// The CLI defaults to `-m2`, not the fastest ALZ class. For legacy decoding the
/// mode identifies an order range; `DecoderOptions::version` selects the actual
/// implementation. These enum discriminants are never serialized.
#[derive(Debug, Clone, Copy, Default, PartialEq, Eq)]
pub enum CompressionMode {
    Store,
    Rle,
    Lz78,
    Lzp,
    Ppm,
    Alz1,
    #[default]
    Alz2,
    Alz3,
}

impl CompressionMode {
    const fn base_order(self) -> u8 {
        match self {
            Self::Store => 0,
            Self::Rle => 1,
            Self::Lz78 => 2,
            Self::Lzp => 8,
            Self::Ppm => 24,
            Self::Alz1 => 40,
            Self::Alz2 => 56,
            Self::Alz3 => 72,
        }
    }
}

/// A validated power-of-two dictionary limit from 1 through 32,768 KiB.
///
/// This is a format/configuration value, not an allocation or host pointer size.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct DictionarySize(u32);

impl DictionarySize {
    pub fn from_kib(kib: u32) -> Result<Self, CodecError> {
        if kib.is_power_of_two() && kib <= 32_768 {
            Ok(Self(kib))
        } else {
            Err(CodecError::InvalidDictionarySize { kib })
        }
    }

    pub const fn kib(self) -> u32 {
        self.0
    }

    pub const fn bytes(self) -> u32 {
        self.0 * 1024
    }
}

/// Preserve `-md`/no setting, `-md-`, and an explicit `-md<size>` separately.
#[derive(Debug, Clone, Copy, Default, PartialEq, Eq)]
pub enum DictionarySetting {
    /// Cap at 4,096 KiB, except LZ78 which caps at 32 KiB.
    #[default]
    Default,
    /// Describe a 1 KiB window and disable matching for ALZ only.
    Disabled,
    /// An explicit cap; LZ78 still cannot exceed 32 KiB.
    Limit(DictionarySize),
}

/// A validated order byte, covering the supported ranges 0 through 87.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct CodecOrder(u8);

impl TryFrom<u8> for CodecOrder {
    type Error = CodecError;

    fn try_from(value: u8) -> Result<Self, Self::Error> {
        if value <= 87 {
            Ok(Self(value))
        } else {
            Err(CodecError::UnsupportedOrder(value))
        }
    }
}

impl CodecOrder {
    pub const fn value(self) -> u8 {
        self.0
    }

    /// Interpret an order in the 0.4/0.6 numbering used by the encoder.
    /// For older archives use the version-aware `DecoderOptions` accessors.
    pub const fn mode(self) -> CompressionMode {
        match self.0 {
            0 => CompressionMode::Store,
            1 => CompressionMode::Rle,
            2..=7 => CompressionMode::Lz78,
            8..=23 => CompressionMode::Lzp,
            24..=39 => CompressionMode::Ppm,
            40..=55 => CompressionMode::Alz1,
            56..=71 => CompressionMode::Alz2,
            // The private field and checked constructor restrict this to 72..=87.
            _ => CompressionMode::Alz3,
        }
    }

    /// The 0.4/0.6 window described by this order, not an encoder's requested cap.
    pub const fn dictionary_size(self) -> Option<DictionarySize> {
        match self.mode() {
            CompressionMode::Store | CompressionMode::Rle => None,
            mode => Some(DictionarySize(1 << (self.0 - mode.base_order()))),
        }
    }
}

/// The archive family byte, including bits consumed by legacy models.
///
/// Preserve all bits when reading. The old reader does not reject unknown bits,
/// and legacy 0.4 models receive the complete byte. The named accessors describe
/// the portable transform flags; they do not run or classify a transform.
#[derive(Debug, Clone, Copy, Default, PartialEq, Eq)]
pub struct FilterFlags(u8);

impl FilterFlags {
    pub const fn from_bits(bits: u8) -> Self {
        Self(bits)
    }

    pub const fn bits(self) -> u8 {
        self.0
    }

    pub const fn executable(self) -> bool {
        self.0 & 1 != 0
    }

    pub const fn multimedia(self) -> bool {
        self.0 & 2 != 0
    }

    pub const fn fax(self) -> bool {
        self.0 & 0x80 != 0
    }
}

/// Header version; the same order byte can select different codec generations.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum FormatVersion {
    Uha02 = 2,
    Uha03 = 3,
    Uha04 = 4,
    Uha06 = 6,
}

impl TryFrom<u8> for FormatVersion {
    type Error = CodecError;

    fn try_from(value: u8) -> Result<Self, Self::Error> {
        match value {
            2 => Ok(Self::Uha02),
            3 => Ok(Self::Uha03),
            4 => Ok(Self::Uha04),
            6 => Ok(Self::Uha06),
            _ => Err(CodecError::UnsupportedVersion(value)),
        }
    }
}

/// Options for one independent encoding operation.
///
/// Models, input and member boundaries belong to the operation, not these
/// copyable settings. Construct fresh options for each job rather than retaining
/// setters from the previous invocation. Input-driven PPM classes and ALZ's
/// fixed dispatch tuning (escape 0, lengths 2/2, lazy 1) remain algorithm choices,
/// not additional public knobs. Passwords, metadata and paths belong above the
/// portable payload codecs.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncoderOptions {
    pub mode: CompressionMode,
    pub dictionary: DictionarySetting,
    /// Controls external LZ78/LZP transforms and internal PPM/ALZ decisions.
    /// Disabling this does not disable the executable transform.
    pub multimedia: bool,
}

impl Default for EncoderOptions {
    fn default() -> Self {
        Self {
            mode: CompressionMode::default(),
            dictionary: DictionarySetting::default(),
            multimedia: true,
        }
    }
}

impl EncoderOptions {
    /// Select the codec's order for the complete solid input, before the archive
    /// writer's empty-input canonicalization. Equality advances to the next
    /// window unless the cap has already been reached.
    ///
    /// Reject sizes beyond the existing 32-bit payload limit before narrowing.
    /// This function allocates nothing and does not initialize or reset a model.
    pub fn codec_order(self, input_size: u64) -> Result<CodecOrder, CodecError> {
        let input_size = u32::try_from(input_size).map_err(|_| CodecError::SizeLimitExceeded {
            size: input_size,
            limit: u64::from(u32::MAX),
        })?;
        let mut order = self.mode.base_order();
        if matches!(self.mode, CompressionMode::Store | CompressionMode::Rle) {
            return Ok(CodecOrder(order));
        }
        let requested_kib = match self.dictionary {
            DictionarySetting::Default => 4096,
            DictionarySetting::Disabled => 1,
            DictionarySetting::Limit(size) => size.kib(),
        };
        let cap_kib = if self.mode == CompressionMode::Lz78 {
            requested_kib.min(32)
        } else {
            requested_kib
        };
        let mut window = 1024;
        while window <= input_size && window < cap_kib * 1024 {
            window *= 2;
            order += 1;
        }
        Ok(CodecOrder(order))
    }

    /// Whether ALZ should search for matches. Other modes do not use this flag.
    pub const fn alz_matching_enabled(self) -> bool {
        matches!(
            self.mode,
            CompressionMode::Alz1 | CompressionMode::Alz2 | CompressionMode::Alz3
        ) && !matches!(self.dictionary, DictionarySetting::Disabled)
    }

    /// Describe the decoder settings written by the current 0.6 archive writer.
    ///
    /// All empty solid payloads are stored as order 0 / family 1, regardless of
    /// the requested codec. Use `codec_order` for algorithm initialization and
    /// this method for the final descriptor. No archive is built here.
    pub fn decoder_options(self, input_size: u64) -> Result<DecoderOptions, CodecError> {
        let order = self.codec_order(input_size)?;
        let (order, family) = if input_size == 0 {
            (CodecOrder(0), 1)
        } else {
            let family = match self.mode {
                CompressionMode::Store | CompressionMode::Rle => 0,
                CompressionMode::Lz78 | CompressionMode::Lzp if self.multimedia => 3,
                _ => 1,
            };
            (order, family)
        };
        Ok(DecoderOptions {
            version: FormatVersion::Uha06,
            order,
            filters: FilterFlags::from_bits(family),
        })
    }
}

/// Validated settings read from an archive, never inferred from current CLI
/// defaults. The output slice supplies the expected size; member boundaries
/// accompany each payload separately. Models must preserve solid-stream and
/// block continuity, then reset for the next independent operation.
///
/// There is deliberately no `Default`: decoding requires the actual header's
/// version, order and complete family byte. Empty-output fast paths and malformed
/// header handling remain the responsibility of the future archive reader.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct DecoderOptions {
    pub version: FormatVersion,
    pub order: CodecOrder,
    pub filters: FilterFlags,
}

impl DecoderOptions {
    /// Name the wire family without implying that its payload decoder is available.
    pub const fn codec_name(self) -> &'static str {
        let order = self.order.value();
        match (self.version, order) {
            (_, 0) | (FormatVersion::Uha03, 80) => "STORE",
            (_, 1) => "RLE",
            (_, 2..=7) => "LZ78",
            (FormatVersion::Uha02, 8..=43) => "PPM/LZ",
            (FormatVersion::Uha03, 8..=21) => "LZP",
            (FormatVersion::Uha03, 22..=35) => "PPM",
            (FormatVersion::Uha03, 36..=79) => "ALZ",
            (FormatVersion::Uha04 | FormatVersion::Uha06, 8..=23) => "LZP",
            (FormatVersion::Uha04 | FormatVersion::Uha06, 24..=39) => "PPM",
            (FormatVersion::Uha04 | FormatVersion::Uha06, 40..=87) => "ALZ",
            _ => "UNKNOWN",
        }
    }

    /// The version-specific window; a recognized descriptor is not a support claim.
    pub const fn dictionary_size(self) -> Option<DictionarySize> {
        let order = self.order.value();
        let exponent = match (self.version, order) {
            (_, 0..=1) | (FormatVersion::Uha03, 80) => return None,
            (_, 2..=7) => order - 2,
            (FormatVersion::Uha02, 8..=43) => (order - 8) % 12,
            (FormatVersion::Uha03, 8..=77) => (order - 8) % 14,
            (FormatVersion::Uha03, 78..=79) => 0,
            (FormatVersion::Uha04 | FormatVersion::Uha06, _) => {
                return self.order.dictionary_size();
            }
            _ => return None,
        };
        Some(DictionarySize(1 << exponent))
    }

    pub fn from_header(version: u8, family: u8, order: u8) -> Result<Self, CodecError> {
        if (version == 2 && order > 43) || (version == 3 && order > 80) {
            return Err(CodecError::UnsupportedOrder(order));
        }
        Ok(Self {
            version: FormatVersion::try_from(version)?,
            order: CodecOrder::try_from(order)?,
            filters: FilterFlags::from_bits(family),
        })
    }
}
