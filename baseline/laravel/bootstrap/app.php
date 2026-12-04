<?php

use Illuminate\Foundation\Application;
use Illuminate\Foundation\Configuration\Exceptions;
use Illuminate\Foundation\Configuration\Middleware;
use Illuminate\Database\QueryException;
use Illuminate\Http\Request;
use Symfony\Component\HttpKernel\Exception\HttpExceptionInterface;

return Application::configure(basePath: dirname(__DIR__))
    ->withRouting(api: __DIR__.'/../routes/api.php', apiPrefix: 'api')
    ->withMiddleware(function (Middleware $middleware): void {
        // No sessions, authentication, rate limiting or response caching.
    })
    ->withExceptions(function (Exceptions $exceptions): void {
        $exceptions->shouldRenderJsonWhen(fn (Request $request, Throwable $e) => true);
        $exceptions->render(function (QueryException $exception, Request $request) {
            return response()->json(['error' => 'Database unavailable'], 503)
                ->header('Cache-Control', 'no-store');
        });
        $exceptions->render(function (HttpExceptionInterface $exception, Request $request) {
            $status = $exception->getStatusCode();
            if ($status === 404 || $status === 405) {
                return response()->json(['error' => $status === 404 ? 'Not found' : 'Method not allowed'], $status)
                    ->withHeaders($status === 405 ? ['Allow' => 'GET'] : [])
                    ->header('Cache-Control', 'no-store');
            }
        });
    })->create();
