-- Validate every response. The same validation cost applies to both targets.
local threads = {}
local expected = '{"id":1,"name":"Taylor","email":"taylor@example.com"}'

function setup(thread)
    table.insert(threads, thread)
end

function init(args)
    invalid = 0
end

function response(status, headers, body)
    if status ~= 200 or body ~= expected then
        invalid = invalid + 1
    end
end

function done(summary, latency, requests)
    local total = 0
    for _, thread in ipairs(threads) do
        total = total + thread:get("invalid")
    end
    io.write(string.format("Validation errors: %d\n", total))
    -- wrk exposes histogram latency values in microseconds.
    io.write(string.format("Mean latency (ms): %.6f\n", latency.mean / 1000))
    io.write(string.format("Median latency (ms): %.6f\n", latency:percentile(50) / 1000))
    io.write(string.format("P95 latency (ms): %.6f\n", latency:percentile(95) / 1000))
end
