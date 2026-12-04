<?php

namespace App\Http\Controllers;

use Illuminate\Http\JsonResponse;
use Illuminate\Http\Request;
use App\Models\User;

final class UserController
{
    public function __invoke(Request $request, string $id): JsonResponse
    {
        // Laravel normally accepts a trailing slash; match the C route exactly.
        if (str_ends_with($request->getPathInfo(), '/')) {
            return $this->error('Not found', 404);
        }
        if ($request->method() !== 'GET') {
            return $this->error('Method not allowed', 405)->header('Allow', 'GET');
        }
        if (!preg_match('/^[0-9]{1,10}$/D', $id) || (int) $id < 1 || (int) $id > 2147483647) {
            return $this->error('Invalid user ID', 400);
        }
        $user = User::find((int) $id);
        if ($user === null) {
            return $this->error('Not found', 404);
        }
        return response()->json(['id' => (int) $user->id, 'name' => $user->name, 'email' => $user->email])
            ->header('Cache-Control', 'no-store');
    }

    private function error(string $message, int $status): JsonResponse
    {
        return response()->json(['error' => $message], $status)->header('Cache-Control', 'no-store');
    }
}
