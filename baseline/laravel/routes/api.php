<?php

use App\Http\Controllers\UserController;
use Illuminate\Support\Facades\Route;

Route::get('/users/{id}', UserController::class);
// The controller rejects HEAD from Route::get and the methods below with JSON 405.
Route::match(['POST', 'PUT', 'PATCH', 'DELETE', 'OPTIONS', 'TRACE', 'CONNECT'],
    '/users/{id}', UserController::class);
