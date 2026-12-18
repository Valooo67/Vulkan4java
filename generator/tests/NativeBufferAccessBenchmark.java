package com.valoplay.flux;

import java.nio.ByteBuffer;
import java.util.Arrays;

/**
 * Diagnostic host-JVM microbenchmark for per-access ByteBuffer duplication.
 * Results are informational and must not be treated as Android-device measurements.
 */
public final class NativeBufferAccessBenchmark {
    private static volatile long sink;
    private static volatile ByteBuffer bufferSink;

    private NativeBufferAccessBenchmark() {}

    public static void main(String[] args) {
        final int iterations = 1_000_000;
        final int rounds = 5;
        try (NativeMemoryBlock memory = NativeMemory.allocate(8L, 8)) {
            ByteBuffer initial = memory.buffer();
            initial.putInt(0, 0x12345678);
            ByteBuffer cached = memory.buffer();

            for (int i = 0; i < 3; i++) {
                runDuplicating(memory, iterations / 5);
                runCached(cached, iterations / 5);
            }

            long[] duplicateTimes = new long[rounds];
            long[] cachedTimes = new long[rounds];
            for (int i = 0; i < rounds; i++) {
                duplicateTimes[i] = timeDuplicating(memory, iterations);
                cachedTimes[i] = timeCached(cached, iterations);
            }

            double duplicateNs = median(duplicateTimes) / (double) iterations;
            double cachedNs = median(cachedTimes) / (double) iterations;
            System.out.printf("ByteBuffer access: duplicate=%.2f ns/op, cached=%.2f ns/op, ratio=%.2fx%n",
                    duplicateNs, cachedNs, duplicateNs / cachedNs);
            if (sink == Long.MIN_VALUE) throw new AssertionError("unreachable");
        }
    }

    private static long timeDuplicating(NativeMemoryBlock memory, int iterations) {
        long start = System.nanoTime();
        runDuplicating(memory, iterations);
        return System.nanoTime() - start;
    }

    private static long timeCached(ByteBuffer cached, int iterations) {
        long start = System.nanoTime();
        runCached(cached, iterations);
        return System.nanoTime() - start;
    }

    private static void runDuplicating(NativeMemoryBlock memory, int iterations) {
        long sum = 0L;
        for (int i = 0; i < iterations; i++) {
            bufferSink = memory.buffer();
            sum += bufferSink.getInt(0);
        }
        sink = sum;
    }

    private static void runCached(ByteBuffer cached, int iterations) {
        long sum = 0L;
        for (int i = 0; i < iterations; i++) {
            bufferSink = cached;
            sum += bufferSink.getInt(0);
        }
        sink = sum;
    }

    private static long median(long[] values) {
        long[] sorted = values.clone();
        Arrays.sort(sorted);
        return sorted[sorted.length / 2];
    }
}
