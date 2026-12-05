// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 joakimskurk
// The video's encoder on a Mac without ffmpeg (tools/video/compose.py uses ffmpeg when there is one): raw RGB24 frames
// on stdin and a WAV into an MP4, H.264 and AAC, the index at the front (it starts at once in a browser).
//   swiftc -O tools/video/encode.swift -o build/video/encode
//   build/video/encode W H FPS FRAMES SOUND.wav OUT.mp4 < frames.rgb
import AVFoundation
import CoreVideo
import Foundation

let a = CommandLine.arguments
guard a.count == 7, let w = Int(a[1]), let h = Int(a[2]), let fps = Int32(a[3]), let nFrames = Int(a[4]) else {
    FileHandle.standardError.write("usage: encode W H FPS FRAMES SOUND.wav OUT.mp4 < frames.rgb\n".data(using: .utf8)!)
    exit(2)
}
let wavURL = URL(fileURLWithPath: a[5]), outURL = URL(fileURLWithPath: a[6])
try? FileManager.default.removeItem(at: outURL)

func fail(_ s: String) -> Never { FileHandle.standardError.write("encode: \(s)\n".data(using: .utf8)!); exit(1) }

let writer: AVAssetWriter
do { writer = try AVAssetWriter(outputURL: outURL, fileType: .mp4) } catch { fail("\(error)") }
writer.shouldOptimizeForNetworkUse = true          // (the moov atom first: faststart)

let vIn = AVAssetWriterInput(mediaType: .video, outputSettings: [
    AVVideoCodecKey: AVVideoCodecType.h264, AVVideoWidthKey: w, AVVideoHeightKey: h,
    AVVideoCompressionPropertiesKey: [AVVideoAverageBitRateKey: 620_000,   // (the screens are still: ~5 MB a minute)
                                      AVVideoProfileLevelKey: AVVideoProfileLevelH264HighAutoLevel,
                                      AVVideoMaxKeyFrameIntervalKey: Int(fps) * 2]])
vIn.expectsMediaDataInRealTime = false
let adaptor = AVAssetWriterInputPixelBufferAdaptor(assetWriterInput: vIn, sourcePixelBufferAttributes: [
    kCVPixelBufferPixelFormatTypeKey as String: kCVPixelFormatType_32BGRA, kCVPixelBufferWidthKey as String: w,
    kCVPixelBufferHeightKey as String: h])
let aIn = AVAssetWriterInput(mediaType: .audio, outputSettings: [
    AVFormatIDKey: kAudioFormatMPEG4AAC, AVSampleRateKey: 44100, AVNumberOfChannelsKey: 2, AVEncoderBitRateKey: 128_000])
aIn.expectsMediaDataInRealTime = false
writer.add(vIn); writer.add(aIn)

let asset = AVURLAsset(url: wavURL)
let reader: AVAssetReader
do { reader = try AVAssetReader(asset: asset) } catch { fail("\(error)") }
let sem = DispatchSemaphore(value: 0)
var track: AVAssetTrack?
asset.loadTracks(withMediaType: .audio) { t, _ in track = t?.first; sem.signal() }
sem.wait()
guard let tr = track else { fail("no sound in \(a[5])") }
let aOut = AVAssetReaderTrackOutput(track: tr, outputSettings: [
    AVFormatIDKey: kAudioFormatLinearPCM, AVLinearPCMBitDepthKey: 16, AVLinearPCMIsFloatKey: false,
    AVLinearPCMIsBigEndianKey: false, AVLinearPCMIsNonInterleaved: false])
reader.add(aOut)
guard reader.startReading(), writer.startWriting() else { fail("cannot start: \(writer.error.map { "\($0)" } ?? "")") }
writer.startSession(atSourceTime: .zero)

let group = DispatchGroup()
let frameBytes = w * h * 3
var k = 0
group.enter()
vIn.requestMediaDataWhenReady(on: DispatchQueue(label: "video")) {
    while vIn.isReadyForMoreMediaData {
        if k >= nFrames { vIn.markAsFinished(); group.leave(); return }
        let data = FileHandle.standardInput.readData(ofLength: frameBytes)
        if data.count < frameBytes { fail("frame \(k): \(data.count) of \(frameBytes) bytes") }
        var pb: CVPixelBuffer?
        guard let pool = adaptor.pixelBufferPool, CVPixelBufferPoolCreatePixelBuffer(nil, pool, &pb) == kCVReturnSuccess,
              let buf = pb else { fail("no pixel buffer") }
        CVPixelBufferLockBaseAddress(buf, [])
        let dst = CVPixelBufferGetBaseAddress(buf)!.assumingMemoryBound(to: UInt8.self)
        let stride = CVPixelBufferGetBytesPerRow(buf)
        data.withUnsafeBytes { (src: UnsafeRawBufferPointer) in
            let s = src.bindMemory(to: UInt8.self)
            for y in 0..<h {
                let row = dst + y * stride
                var i = y * w * 3
                for x in 0..<w {
                    row[x * 4] = s[i + 2]; row[x * 4 + 1] = s[i + 1]; row[x * 4 + 2] = s[i]; row[x * 4 + 3] = 255
                    i += 3
                }
            }
        }
        CVPixelBufferUnlockBaseAddress(buf, [])
        if !adaptor.append(buf, withPresentationTime: CMTime(value: CMTimeValue(k), timescale: fps)) {
            fail("frame \(k): \(writer.error.map { "\($0)" } ?? "not written")")
        }
        k += 1
    }
}
group.enter()
aIn.requestMediaDataWhenReady(on: DispatchQueue(label: "audio")) {
    while aIn.isReadyForMoreMediaData {
        if let sb = aOut.copyNextSampleBuffer() {
            if !aIn.append(sb) { fail("sound: \(writer.error.map { "\($0)" } ?? "not written")") }
        } else {
            aIn.markAsFinished(); group.leave(); return
        }
    }
}
group.wait()
let done = DispatchSemaphore(value: 0)
writer.finishWriting { done.signal() }
done.wait()
if writer.status != .completed { fail("\(writer.error.map { "\($0)" } ?? "not completed")") }
print("encode: \(a[6]): \(k) frames at \(fps) fps, H.264 and AAC")
