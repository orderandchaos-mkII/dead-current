//! Read the desktop gzip/zlib packs and supply a growing wasm heap. No
//! gameplay code lives here. Desktop builds don't link this crate.
use flate2::{bufread::{GzDecoder, MultiGzDecoder}, read::ZlibDecoder};
use std::alloc::{alloc, dealloc, Layout};
use std::ffi::{CStr, CString};
use std::io::{self, BufReader, Read};
use std::{ptr, slice};

extern "C" {
    fn webSize(path: *const u8) -> i32;
    fn webRead(path: *const u8, dest: *mut u8, start: usize, count: usize) -> i32;
}

// Store a length header for size-less C++ delete. Both payload and header
// stay aligned even when the module has to grow its linear memory.
const ALIGN: usize = 16;

#[no_mangle]
pub unsafe extern "C" fn dc_alloc(len: usize) -> *mut u8 {
    let Ok(layout) = Layout::from_size_align(len.saturating_add(ALIGN), ALIGN) else {
        return ptr::null_mut();
    };
    let p = alloc(layout);
    if p.is_null() { return p; }
    p.cast::<usize>().write(layout.size());
    p.add(ALIGN)
}

#[no_mangle]
pub unsafe extern "C" fn dc_free(p: *mut u8) {
    if p.is_null() { return; }
    let head = p.sub(ALIGN);
    let layout = Layout::from_size_align_unchecked(head.cast::<usize>().read(), ALIGN);
    dealloc(head, layout);
}

// Compressed packs already live in the browser's asset map. Copying a
// whole second pack here can leave a very large hole in the linear heap
// after a level change. Read only the chunk the inflater needs.
struct Asset {
    name: CString,
    offset: usize,
    size: usize,
}
impl Read for Asset {
    fn read(&mut self, dst: &mut [u8]) -> io::Result<usize> {
        let count = dst.len().min(self.size - self.offset);
        if count == 0 { return Ok(0); }
        let n = unsafe {
            webRead(self.name.as_ptr().cast(), dst.as_mut_ptr(), self.offset, count)
        };
        if n != count as i32 { return Err(io::ErrorKind::UnexpectedEof.into()); }
        self.offset += count;
        Ok(count)
    }
}

pub struct Reader {
    stream: MultiGzDecoder<BufReader<Asset>>,
    end: bool,
    failed: bool,
}

#[no_mangle]
pub unsafe extern "C" fn gzopen(path: *const u8, _: *const u8) -> *mut Reader {
    let len = webSize(path);
    if !(1..=64*1024*1024).contains(&len) { return ptr::null_mut(); }
    let file = Asset {
        name: CStr::from_ptr(path.cast()).to_owned(),
        offset: 0,
        size: len as usize,
    };
    Box::into_raw(Box::new(Reader {
        stream: MultiGzDecoder::new(BufReader::with_capacity(64 * 1024, file)),
        end: false, failed: false,
    }))
}

// Seek in the compressed copy held by the browser. Restrict the reader
// to one member and require a verified CRC and exact output size.
#[no_mangle]
pub unsafe extern "C" fn dc_read_page(path: *const u8, start: usize, end: usize, dest: *mut u8, len: usize) -> i32 {
    let size = webSize(path);
    if start >= end || size <= 0 || end > size as usize { return -1; }
    let file = Asset { name:CStr::from_ptr(path.cast()).to_owned(), offset:start, size:end };
    let mut z = GzDecoder::new(BufReader::with_capacity(64 * 1024, file));
    if z.read_exact(slice::from_raw_parts_mut(dest,len)).is_err() || !matches!(z.read(&mut [0]),Ok(0)) {
        return -1;
    }
    let r = z.into_inner();
    if r.buffer().is_empty() && r.get_ref().offset==end { 0 } else { -1 }
}

#[no_mangle]
pub unsafe extern "C" fn gzread(reader: *mut Reader, dest: *mut u8, len: usize) -> i32 {
    if len == 0 { return 0; }
    let r = &mut *reader;
    let out = slice::from_raw_parts_mut(dest, len);
    let mut pos = 0;
    while pos < len {
        match r.stream.read(&mut out[pos..]) {
            Ok(0) => { r.end = true; break; }
            Ok(n) => pos += n,
            Err(_) => { r.failed = true; return -1; }
        }
    }
    pos as i32
}

#[no_mangle]
pub unsafe extern "C" fn gzgetc(reader: *mut Reader) -> i32 {
    let mut b = 0u8;
    if gzread(reader, &mut b, 1)==1 { i32::from(b) } else { -1 }
}

#[no_mangle]
pub unsafe extern "C" fn gzeof(reader: *const Reader) -> i32 {
    i32::from((*reader).end)
}

#[no_mangle]
pub unsafe extern "C" fn gzclose(reader: *mut Reader) -> i32 {
    let mut r = Box::from_raw(reader);
    // A final read triggers checksum verification even on an exact fill.
    if r.failed || (!r.end && !matches!(r.stream.read(&mut [0]), Ok(0))) { -1 } else { 0 }
}

#[no_mangle]
pub unsafe extern "C" fn uncompress(out: *mut u8, n: *mut usize, src: *const u8, size: usize) -> i32 {
    let mut z = ZlibDecoder::new(slice::from_raw_parts(src, size));
    if z.read_exact(slice::from_raw_parts_mut(out,*n)).is_ok() && matches!(z.read(&mut [0]), Ok(0)) {
        0
    } else { -1 }
}

#[no_mangle]
pub unsafe extern "C" fn crc32(seed: u32, data: *const u8, len: usize) -> u32 {
    let mut h = crc32fast::Hasher::new_with_initial(seed);
    if len>0 { h.update(slice::from_raw_parts(data,len)); }
    h.finalize()
}
