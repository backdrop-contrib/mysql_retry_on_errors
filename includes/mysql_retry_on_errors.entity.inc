<?php

/**
 * Saves entities which use core's default class, and retries if there is a temporary database error.
 */
class MysqlRetryOnErrorsEntityStorageController extends EntityDatabaseStorageController {
  use MysqlRetryOnErrorsSaveTrait;
}
